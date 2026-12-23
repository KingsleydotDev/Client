#include "component/botlib/control/objectives.hpp"
#include "component/botlib/control/ai.hpp"
#include "component/botlib/control/state.hpp"
#include "component/botlib/waypoints/waypoints.hpp"
#include <cstdio>
#include <cstring>

namespace jb::bots
{
    struct ObjectiveLimits
    {
        static constexpr int points      = 16;
        static constexpr int useTriggers = 32;
    };


    struct ObjectiveScan
    {
        static constexpr int   gametypeRecheckFrames = 20;
        static constexpr int   refreshFrames         = 2;
        static constexpr float nodeMoveUnits         = 32.0f;
    };

    struct PlayerBox
    {
        static constexpr float halfWidth           = 15.0f;
        static constexpr float height              = 70.0f;
        static constexpr float standRoomLiftUnits  = 4.0f;
        static constexpr float standRoomHalfHeight = 31.0f;
        static constexpr float touchMargin         = 2.0f;
    };

    struct UseTrigger
    {
        static constexpr float reach         = 128.0f;
        static constexpr float eyeRise       = 60.0f;
        static constexpr int   sightMask     = 0x11;
        static constexpr float matchUnits    = 64.0f;
        static constexpr float fallbackUnits = 512.0f;
        static constexpr float moveUnits     = 8.0f;
    };

    struct GametypeEntry
    {
        const char* name;
        Gametype gametype;
    };

    static const GametypeEntry gametypeNames[] = {
        { "dm", GametypeDm },
        { "war", GametypeWar },
        { "dom", GametypeDom },
        { "sd", GametypeSd },
        { "sab", GametypeSab },
        { "ctf", GametypeCtf },
        { "koth", GametypeKoth },
        { "dd", GametypeDd },
        { "oneflag", GametypeOneflag },
        { "arena", GametypeArena },
        { "gtnw", GametypeGtnw },
        { "vip", GametypeVip },
        { "tdm", GametypeWar },
        { "vs", GametypeVs },
        { "be", GametypeVip },
        { "as", GametypeDm },
        { "os", GametypeDm },
        { "gun", GametypeDm },
        { "oic", GametypeDm },
        { "merc", GametypeDm },
        { "glad", GametypeDm },
        { "hvt", GametypeDm },
        { "gg", GametypeWar },
        { "joe", GametypeWar },
        { "crank", GametypeWar },
        { "mtdm", GametypeWar },
        { "cwtest", GametypeWar },
        { "convoy", GametypeWar },
        { "escortplus", GametypeWar },
    };

    struct IconRole
    {
        const char* name;
        int role;
        bool hasLabel;
        bool isFlag;
        bool isOwn;
        int ownerTeam = 0;
        int ownerRole = RoleNone;
    };

    static const IconRole iconRoles[] = {
        { "compass_point_neutral", RoleCapture, false, false, false },
        { "compass_point_mi6", RoleCapture, false, false, false, 2, RoleDefend },
        { "compass_point_org", RoleCapture, false, false, false, 1, RoleDefend },
        { "compass_point_num", RoleDefend, true, false, true, 2, RoleDefuse },
        { "waypoint_capture_flag", RolePickup, false, true, false },
        { "waypoint_defend_flag", RoleDefend, false, true, true },
        { "waypoint_return_flag", RolePickup, false, true, true },
        { "waypoint_captureneutral", RoleCapture, true, false, false },
        { "waypoint_capture", RoleCapture, true, false, false },
        { "waypoint_defend", RoleDefend, true, false, true },
        { "waypoint_target", RolePlant, true, false, false },
        { "waypoint_defuse", RoleDefuse, true, false, true },
        { "waypoint_bomb", RolePickup, false, false, false },
        { "waypoint_escort", RoleEscort, false, false, true },
        { "waypoint_kill", RoleKill, false, false, false },
        { "compass_objpoint_ammo_friendly", RoleCrate, false, false, true },
        { "compass_objpoint_ammo_enemy", RoleCrate, false, false, false },
    };

    static Gametype currentGametype = GametypeUnknown;
    static char gametypeName[16] = "";
    static dvar_t* gametypeDvar = nullptr;
    static int gametypeRecheckTick = -1;
    static int refreshTick = -1;

    static ObjectivePoint points[BotLimits::teams][ObjectiveLimits::points] = {};
    static int pointCounts[BotLimits::teams] = {};
    static int lastRoles[BotLimits::teams][levelObjectiveCount] = {};
    static float homeBase[BotLimits::teams][3] = {};
    static bool hasHomeBase[BotLimits::teams] = {};

    static int slotNodes[levelObjectiveCount] = {};
    static bool hasSlotNode[levelObjectiveCount] = {};
    static float slotNodeOrigins[levelObjectiveCount][3] = {};

    static int useTriggerEntities[ObjectiveLimits::useTriggers] = {};
    static int useTriggerCount = 0;
    static bool hasScannedUseTriggers = false;
    static int useTriggerNodes[ObjectiveLimits::useTriggers] = {};
    static bool hasTriggerNode[ObjectiveLimits::useTriggers] = {};
    static float useTriggerNodeCentres[ObjectiveLimits::useTriggers][3] = {};


    static void ReadGametype()
    {
        if (!gametypeDvar)
        {
            gametypeDvar = Dvar_FindVar("g_gametype");
        }
        if (!gametypeDvar)
        {
            return;
        }

        const char* name = gametypeDvar->current.string;
        if (!name || std::strcmp(name, gametypeName) == 0)
        {
            return;
        }

        _snprintf_s(gametypeName, sizeof(gametypeName), _TRUNCATE, "%s", name);
        currentGametype = GametypeUnknown;
        for (const GametypeEntry& entry : gametypeNames)
        {
            if (std::strcmp(entry.name, name) == 0)
            {
                currentGametype = entry.gametype;
                break;
            }
        }
        BotLog("gametype %s%s", gametypeName, IsObjectiveMode() ? " (objective mode)" : " (kills)");
    }


    static bool TryMatchIcon(const char* icon, const IconRole** outEntry, char* outLabel)
    {
        for (const IconRole& entry : iconRoles)
        {
            const std::size_t length = std::strlen(entry.name);
            if (std::strncmp(icon, entry.name, length) != 0)
            {
                continue;
            }
            const char* rest = icon + length;
            if (*rest == 0)
            {
                *outEntry = &entry;
                *outLabel = 0;
                return true;
            }
            if (entry.hasLabel && rest[0] == '_' && rest[1] != 0 && rest[2] == 0)
            {
                *outEntry = &entry;
                *outLabel = rest[1];
                return true;
            }
        }
        return false;
    }


    static const char* IconNameOf(int icon)
    {
        if (icon <= 0 || icon >= csMaterialCount)
        {
            return nullptr;
        }
        const unsigned int id = SV_GetConfigstringConst(csMaterials + icon);
        if (id == 0)
        {
            return nullptr;
        }
        return SL_ConvertToString(static_cast<unsigned short>(id));
    }


    static bool TryGetObjectiveOrigin(const objective_t* objective, float* outOrigin, int* outCarrier)
    {
        *outCarrier = -1;
        const int entNum = objective->entNum;
        if (entNum == entityNumNone || entNum < 0 || entNum >= gentityMaxEntities)
        {
            const float* origin = objective->origin;
            outOrigin[0] = origin[0];
            outOrigin[1] = origin[1];
            outOrigin[2] = origin[2];
            return true;
        }
        const gentity_s* entity = &g_entities[entNum];
        const bool isPlayer = entity->client != nullptr;
        if (isPlayer && entNum <= clientLimit)
        {
            const PlayerView carrier = ReadPlayerView(entNum);
            if (!carrier.isPlaying)
            {
                return false;
            }
            FeetOf(carrier, outOrigin);
            *outCarrier = entNum;
            return true;
        }
        const float* origin = entity->r.currentOrigin;
        outOrigin[0] = origin[0];
        outOrigin[1] = origin[1];
        outOrigin[2] = origin[2];
        return true;
    }


    static int NodeForSlot(int slot, const float* origin)
    {
        if (!waypoints::IsLoaded())
        {
            return -1;
        }
        const float dx = origin[0] - slotNodeOrigins[slot][0];
        const float dy = origin[1] - slotNodeOrigins[slot][1];
        const float dz = origin[2] - slotNodeOrigins[slot][2];
        if (hasSlotNode[slot] && dx * dx + dy * dy + dz * dz < ObjectiveScan::nodeMoveUnits * ObjectiveScan::nodeMoveUnits)
        {
            return slotNodes[slot];
        }
        hasSlotNode[slot] = true;
        slotNodes[slot] = waypoints::Nearest(origin);
        slotNodeOrigins[slot][0] = origin[0];
        slotNodeOrigins[slot][1] = origin[1];
        slotNodeOrigins[slot][2] = origin[2];
        return slotNodes[slot];
    }


    static bool IsUseTriggerClass(const char* classname)
    {
        return classname && (std::strcmp(classname, "trigger_use_touch") == 0 || std::strcmp(classname, "trigger_use") == 0);
    }


    static const char* EntityClassname(const gentity_s* entity)
    {
        const unsigned short classname = entity->classname;
        if (!classname)
        {
            return nullptr;
        }
        return SL_ConvertToString(classname);
    }


    static void ScanUseTriggers()
    {
        useTriggerCount = 0;
        const gentity_s* entities = g_entities;
        for (int number = 0; number < gentityMaxEntities && useTriggerCount < ObjectiveLimits::useTriggers; ++number)
        {
            const char* classname = EntityClassname(&entities[number]);
            if (!IsUseTriggerClass(classname))
            {
                continue;
            }
            useTriggerEntities[useTriggerCount] = number;
            useTriggerNodes[useTriggerCount] = -1;
            hasTriggerNode[useTriggerCount] = false;
            ++useTriggerCount;
        }
        hasScannedUseTriggers = true;
        BotLog("objectives: %d use trigger(s) on the map", useTriggerCount);
    }


    static bool TryGetUseTriggerBounds(int trigger, float* mins, float* maxs)
    {
        if (trigger < 0 || trigger >= useTriggerCount)
        {
            return false;
        }
        const gentity_s* entity = &g_entities[useTriggerEntities[trigger]];
        const char* classname = EntityClassname(entity);
        if (!IsUseTriggerClass(classname))
        {
            hasScannedUseTriggers = false;
            return false;
        }
        for (int axis = 0; axis < 3; ++axis)
        {
            mins[axis] = entity->r.absmin[axis];
            maxs[axis] = entity->r.absmax[axis];
        }
        return true;
    }


    static int FindUseTrigger(const float* origin)
    {
        if (!hasScannedUseTriggers)
        {
            ScanUseTriggers();
        }
        int best = -1;
        float bestSq = UseTrigger::fallbackUnits * UseTrigger::fallbackUnits;
        for (int trigger = 0; trigger < useTriggerCount; ++trigger)
        {
            float mins[3];
            float maxs[3];
            if (!TryGetUseTriggerBounds(trigger, mins, maxs))
            {
                continue;
            }
            const bool isNear = origin[0] > mins[0] - UseTrigger::matchUnits && origin[0] < maxs[0] + UseTrigger::matchUnits
                && origin[1] > mins[1] - UseTrigger::matchUnits && origin[1] < maxs[1] + UseTrigger::matchUnits
                && origin[2] > mins[2] - UseTrigger::matchUnits && origin[2] < maxs[2] + UseTrigger::matchUnits;
            float distanceSq = 0.0f;
            for (int axis = 0; axis < 3; ++axis)
            {
                const float offset = origin[axis] - (mins[axis] + maxs[axis]) * 0.5f;
                distanceSq += offset * offset;
            }
            if (isNear)
            {
                distanceSq *= 0.01f;
            }
            if (distanceSq < bestSq)
            {
                best = trigger;
                bestSq = distanceSq;
            }
        }
        return best;
    }


    static void NoteRoleChange(int team, const ObjectivePoint& point)
    {
        if (lastRoles[team][point.slot] == point.role)
        {
            return;
        }
        lastRoles[team][point.slot] = point.role;
        char labelText = '-';
        if (point.label)
        {
            labelText = point.label;
        }
        BotLog("objective team %d slot %d %s %c at %.0f %.0f %.0f carrier %d node %d trigger %d", team, point.slot,
            RoleName(point.role), labelText, point.origin[0], point.origin[1], point.origin[2], point.carrier,
            point.node, point.trigger);
    }


    static void ReadLiveObjectives()
    {
        bool isSeen[BotLimits::teams][levelObjectiveCount] = {};
        for (int team = 0; team < BotLimits::teams; ++team)
        {
            pointCounts[team] = 0;
        }

        for (int slot = 0; slot < levelObjectiveCount; ++slot)
        {
            const objective_t* objective = &level_objectives[slot];
            const int state = objective->state;
            if (state != objectiveStateActive && state != objectiveStateCurrent)
            {
                continue;
            }
            const char* iconName = IconNameOf(objective->icon);
            if (!iconName)
            {
                continue;
            }
            const IconRole* entry = nullptr;
            char label = 0;
            if (!TryMatchIcon(iconName, &entry, &label))
            {
                continue;
            }

            ObjectivePoint point = {};
            point.slot = slot;
            point.role = entry->role;
            point.label = label;
            point.isFlag = entry->isFlag || currentGametype == GametypeCtf;
            point.isOwn = entry->isOwn;
            point.node = -1;
            point.trigger = -1;
            if (!TryGetObjectiveOrigin(objective, point.origin, &point.carrier))
            {
                continue;
            }
            if (point.role == RolePlant && point.carrier >= 0)
            {
                point.role = RoleKill;
            }
            if ((point.role == RoleKill || point.role == RoleEscort) && point.carrier < 0)
            {
                continue;
            }
            if (point.carrier < 0)
            {
                point.node = NodeForSlot(slot, point.origin);
            }
            if (point.role == RolePlant || point.role == RoleDefuse || entry->ownerRole == RoleDefuse)
            {
                point.trigger = FindUseTrigger(point.origin);
            }

            const int team = objective->teamNum;
            for (int viewer = 0; viewer < BotLimits::teams; ++viewer)
            {
                if ((team != 0 && team != viewer) || pointCounts[viewer] >= ObjectiveLimits::points)
                {
                    continue;
                }
                ObjectivePoint& seen = points[viewer][pointCounts[viewer]];
                seen = point;
                if (entry->ownerTeam != 0 && entry->ownerTeam == viewer)
                {
                    seen.role = entry->ownerRole;
                    seen.isOwn = true;
                }
                ++pointCounts[viewer];
                isSeen[viewer][slot] = true;
                NoteRoleChange(viewer, seen);
                if (point.role == RoleDefend && entry->isFlag)
                {
                    homeBase[viewer][0] = point.origin[0];
                    homeBase[viewer][1] = point.origin[1];
                    homeBase[viewer][2] = point.origin[2];
                    hasHomeBase[viewer] = true;
                }
            }
        }

        for (int team = 0; team < BotLimits::teams; ++team)
        {
            for (int slot = 0; slot < levelObjectiveCount; ++slot)
            {
                if (!isSeen[team][slot] && lastRoles[team][slot] != RoleNone)
                {
                    lastRoles[team][slot] = RoleNone;
                    BotLog("objective team %d slot %d gone", team, slot);
                }
            }
        }
    }


    void RefreshObjectives()
    {
        if (gametypeRecheckTick < 0 || debugTick - gametypeRecheckTick >= ObjectiveScan::gametypeRecheckFrames)
        {
            gametypeRecheckTick = debugTick;
            ReadGametype();
        }

        if (refreshTick >= 0 && debugTick - refreshTick < ObjectiveScan::refreshFrames)
        {
            return;
        }
        refreshTick = debugTick;
        if (currentGametype == GametypeUnknown)
        {
            for (int team = 0; team < BotLimits::teams; ++team)
            {
                pointCounts[team] = 0;
            }
            return;
        }
        ReadLiveObjectives();
    }


    void ForgetObjectives()
    {
        for (int team = 0; team < BotLimits::teams; ++team)
        {
            pointCounts[team] = 0;
            hasHomeBase[team] = false;
            for (int slot = 0; slot < levelObjectiveCount; ++slot)
            {
                lastRoles[team][slot] = RoleNone;
            }
        }
        for (int slot = 0; slot < levelObjectiveCount; ++slot)
        {
            hasSlotNode[slot] = false;
        }
        useTriggerCount = 0;
        hasScannedUseTriggers = false;
        gametypeName[0] = 0;
        currentGametype = GametypeUnknown;
        gametypeRecheckTick = -1;
        refreshTick = -1;
    }


    Gametype CurrentGametype()
    {
        return currentGametype;
    }


    const char* GametypeName()
    {
        return gametypeName[0] ? gametypeName : "?";
    }


    const char* RoleName(int role)
    {
        static const char* const names[RoleCount] = {
            "none", "capture", "defend", "plant", "defuse", "pickup", "escort", "kill", "crate",
        };
        if (role < 0 || role >= RoleCount)
        {
            return "?";
        }
        return names[role];
    }


    bool IsTeamBased()
    {
        return currentGametype != GametypeDm;
    }


    bool IsObjectiveMode()
    {
        switch (currentGametype)
        {
        case GametypeDom:
        case GametypeSd:
        case GametypeSab:
        case GametypeCtf:
        case GametypeKoth:
        case GametypeDd:
        case GametypeOneflag:
        case GametypeGtnw:
        case GametypeVs:
            return true;
        default:
            return false;
        }
    }


    bool IsBombMode()
    {
        return currentGametype == GametypeSd || currentGametype == GametypeSab || currentGametype == GametypeDd
            || currentGametype == GametypeVs;
    }


    int ObjectiveCount(int team)
    {
        if (team < 0 || team >= BotLimits::teams)
        {
            return 0;
        }
        return pointCounts[team];
    }


    const ObjectivePoint& ObjectiveAt(int team, int index)
    {
        return points[team][index];
    }


    const ObjectivePoint* FindObjective(int team, int slot)
    {
        for (int i = 0; i < ObjectiveCount(team); ++i)
        {
            if (points[team][i].slot == slot)
            {
                return &points[team][i];
            }
        }
        return nullptr;
    }


    const ObjectivePoint* CarriedObjective(int team, int clientNum)
    {
        for (int i = 0; i < ObjectiveCount(team); ++i)
        {
            if (points[team][i].role == RoleEscort && points[team][i].carrier == clientNum)
            {
                return &points[team][i];
            }
        }
        return nullptr;
    }


    bool TryGetCompassCarrier(int team, int clientNum, float* outFeet)
    {
        for (int i = 0; i < ObjectiveCount(team); ++i)
        {
            const ObjectivePoint& point = points[team][i];
            if (point.role == RoleKill && point.carrier == clientNum)
            {
                outFeet[0] = point.origin[0];
                outFeet[1] = point.origin[1];
                outFeet[2] = point.origin[2];
                return true;
            }
        }
        return false;
    }


    bool HasSingleBomb(int team)
    {
        for (int i = 0; i < ObjectiveCount(team); ++i)
        {
            const ObjectivePoint& point = points[team][i];
            if (!point.isFlag && (point.role == RoleEscort || point.role == RolePickup))
            {
                return true;
            }
        }
        return false;
    }


    bool TryGetHomeBase(int team, float* out)
    {
        if (team <= 0 || team >= BotLimits::teams || !hasHomeBase[team])
        {
            return false;
        }
        out[0] = homeBase[team][0];
        out[1] = homeBase[team][1];
        out[2] = homeBase[team][2];
        return true;
    }


    static bool HasUseSight(const float* from, const float* to)
    {
        static const float pointSize[3] = { 0.0f, 0.0f, 0.0f };
        const float* const extents = pointSize;
        const std::uintptr_t target = Resolve(0x10428D90);
        const int contentMask = UseTrigger::sightMask;
        const int skip = entityNumNone;
        int isClear = 0;
        __asm
        {
            push esi
            push edi
            push 0
            push 0
            push contentMask
            push skip
            push skip
            push extents
            push extents
            mov edi, from
            mov esi, to
            call target
            add esp, 1Ch
            mov isClear, eax
            pop edi
            pop esi
        }
        return isClear != 0;
    }


    bool IsInsideUseTrigger(int trigger, const float* feet)
    {
        float mins[3];
        float maxs[3];
        if (!TryGetUseTriggerBounds(trigger, mins, maxs))
        {
            return false;
        }
        const char* classname = EntityClassname(&g_entities[useTriggerEntities[trigger]]);
        if (classname && std::strcmp(classname, "trigger_use") == 0)
        {
            const float eye[3] = { feet[0], feet[1], feet[2] + UseTrigger::eyeRise };
            const float centre[3] = { (mins[0] + maxs[0]) * 0.5f, (mins[1] + maxs[1]) * 0.5f, (mins[2] + maxs[2]) * 0.5f };
            const float dx = centre[0] - eye[0];
            const float dy = centre[1] - eye[1];
            const float dz = centre[2] - eye[2];
            const float useReach = UseTrigger::reach - PlayerBox::touchMargin;
            return dx * dx + dy * dy + dz * dz < useReach * useReach
                && HasUseSight(eye, centre);
        }
        const float reach = PlayerBox::halfWidth - PlayerBox::touchMargin;
        return feet[0] + reach > mins[0] && feet[0] - reach < maxs[0]
            && feet[1] + reach > mins[1] && feet[1] - reach < maxs[1]
            && feet[2] + PlayerBox::height - PlayerBox::touchMargin > mins[2] && feet[2] + PlayerBox::touchMargin < maxs[2];
    }


    bool TryGetUseTriggerCentre(int trigger, float* out)
    {
        float mins[3];
        float maxs[3];
        if (!TryGetUseTriggerBounds(trigger, mins, maxs))
        {
            return false;
        }
        out[0] = (mins[0] + maxs[0]) * 0.5f;
        out[1] = (mins[1] + maxs[1]) * 0.5f;
        out[2] = mins[2];
        return true;
    }


    static bool HasStandingRoom(const float* origin)
    {
        const float start[3] = { origin[0], origin[1], origin[2] + PlayerBox::standRoomLiftUnits };
        const Bounds bounds = { { 0.0f, 0.0f, PlayerBox::standRoomHalfHeight }, { PlayerBox::halfWidth, PlayerBox::halfWidth, PlayerBox::standRoomHalfHeight } };
        const IgnoreEntParams ignore = { -1, -1, false, false, false, false };
        trace_t trace = {};
        SV_Trace(&trace, start, start, &bounds, &ignore, maskPlayerSolidNoBodies, 0, nullptr, 1);
        return trace.startsolid == 0 && trace.allsolid == 0;
    }


    int UseTriggerNode(int trigger)
    {
        float centre[3];
        if (!waypoints::IsLoaded() || !TryGetUseTriggerCentre(trigger, centre))
        {
            return -1;
        }
        const float dx = centre[0] - useTriggerNodeCentres[trigger][0];
        const float dy = centre[1] - useTriggerNodeCentres[trigger][1];
        const float dz = centre[2] - useTriggerNodeCentres[trigger][2];
        if (hasTriggerNode[trigger] && dx * dx + dy * dy + dz * dz < UseTrigger::moveUnits * UseTrigger::moveUnits)
        {
            return useTriggerNodes[trigger];
        }
        hasTriggerNode[trigger] = true;

        int best = -1;
        float bestSq = 0.0f;
        int bestBlocked = -1;
        float bestBlockedSq = 0.0f;
        for (int node = 0; node < waypoints::Count(); ++node)
        {
            if (waypoints::ChildCount(node) == 0 || !IsInsideUseTrigger(trigger, waypoints::Origin(node)))
            {
                continue;
            }
            const float distanceSq = DistanceSq2D(waypoints::Origin(node), centre);
            if (!HasStandingRoom(waypoints::Origin(node)))
            {
                if (bestBlocked < 0 || distanceSq < bestBlockedSq)
                {
                    bestBlocked = node;
                    bestBlockedSq = distanceSq;
                }
                continue;
            }
            if (best < 0 || distanceSq < bestSq)
            {
                best = node;
                bestSq = distanceSq;
            }
        }
        if (best < 0)
        {
            best = bestBlocked;
        }
        else if (bestBlocked >= 0 && bestBlockedSq < bestSq)
        {
            BotLog("objectives: use trigger %d skips node %d, no standing room there", trigger, bestBlocked);
        }
        useTriggerNodes[trigger] = best;
        useTriggerNodeCentres[trigger][0] = centre[0];
        useTriggerNodeCentres[trigger][1] = centre[1];
        useTriggerNodeCentres[trigger][2] = centre[2];
        BotLog("objectives: use trigger %d (entity %d) node %d", trigger, useTriggerEntities[trigger], best);
        return best;
    }
}
