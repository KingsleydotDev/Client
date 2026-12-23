#include "component/botlib/control/ai.hpp"
#include <cmath>

namespace jb::bots
{
    struct TurretSearch
    {
        static constexpr int   checkMs        = 15000;
        static constexpr int   checkSpreadMs  = 5000;
        static constexpr int   usePercent     = 6;
        static constexpr float searchUnits    = 700.0f;
        static constexpr float spotBackUnits  = 34.0f;
        static constexpr float spotNodeUnits  = 64.0f;
        static constexpr float useRiseUnits   = 16.0f;
        static constexpr float floorDropUnits = 80.0f;
        static constexpr float approachUnits  = 120.0f;
        static constexpr float spotReachUnits = 14.0f;
        static constexpr float spotRiseUnits  = 40.0f;
        static constexpr int   cooldownMs     = 60000;
    };

    struct TurretStay
    {
        static constexpr float sweepMaxDeg    = 35.0f;
        static constexpr int   sweepPeriodMs  = 7000;
        static constexpr int   walkMs         = 20000;
        static constexpr int   mountMs        = 3000;
        static constexpr int   leaveMs        = 2500;
        static constexpr int   stayMinMs      = 15000;
        static constexpr int   stayMaxMs      = 35000;
        static constexpr int   idleLeaveMs    = 12000;
        static constexpr int   useFrames      = 8;
        static constexpr int   usePressFrames = 2;
    };

    enum TurretPhase
    {
        TurretNone = 0,
        TurretWalking,
        TurretMounting,
        TurretMounted,
        TurretLeaving,
    };

    static int turretClaimUntil[gentityMaxEntities] = {};


    bool IsOnTurret(int clientNum)
    {
        return (PlayerStateOf(clientNum)->eFlags & eFlagUsingTurret) != 0;
    }


    static void EndTurret(int clientNum, int now, const char* reason)
    {
        BotState& bot = bots[clientNum];
        BotLog("turret client %d leaves turret %d: %s", clientNum, bot.turretEntity, reason);
        if (bot.turretEntity >= 0 && bot.turretEntity < gentityMaxEntities)
        {
            turretClaimUntil[bot.turretEntity] = now + TurretSearch::cooldownMs;
        }
        bot.turretEntity = -1;
        bot.turretPhase = TurretNone;
        bot.turretCheckTime = now + TurretSearch::checkMs;
    }


    static bool CanUseTurretWith(const WeaponInfo& weapon)
    {
        return weapon.index && (weapon.weapClass == weapClassRifle || weapon.weapClass == weapClassSmg
            || weapon.weapClass == weapClassMg);
    }


    static bool TryPlanTurret(int clientNum, const PlayerView& self, int now)
    {
        BotState& bot = bots[clientNum];
        if (now < bot.turretCheckTime)
        {
            return false;
        }
        bot.turretCheckTime = now + TurretSearch::checkMs + IrandMs(0, TurretSearch::checkSpreadMs);
        const Personality& personality = bot.personality;
        if (bot.task.priority >= PriorityObjective || bot.targetClient >= 0 || IsUsingObjective(clientNum)
            || bot.hazardShotEntity >= 0 || bot.ksPhase != 0 || personality.isQuickscoper
            || personality.isMeleeOnly || !CanUseTurretWith(ReadWeapon(PlayerStateOf(clientNum))))
        {
            return false;
        }
        if (!RollPercent(ScaleByTrait(TurretSearch::usePercent, personality.caution)))
        {
            return false;
        }
        float feet[3];
        FeetOf(self, feet);
        MapTurret turret = {};
        if (!TryGetNearestFreeTurret(feet, TurretSearch::searchUnits, &turret) || now < turretClaimUntil[turret.entity])
        {
            return false;
        }
        const float yawRad = turret.centerYaw / radToDeg;
        const float spot[3] = { turret.origin[0] - std::cos(yawRad) * TurretSearch::spotBackUnits,
                                turret.origin[1] - std::sin(yawRad) * TurretSearch::spotBackUnits, turret.origin[2] };
        const int node = waypoints::Nearest(spot);
        if (node < 0)
        {
            return false;
        }
        const float* nodeOrigin = waypoints::Origin(node);
        if (DistanceSq2D(nodeOrigin, spot) > TurretSearch::spotNodeUnits * TurretSearch::spotNodeUnits
            || nodeOrigin[2] > turret.origin[2] + TurretSearch::useRiseUnits || turret.origin[2] - nodeOrigin[2] > TurretSearch::floorDropUnits)
        {
            return false;
        }
        bot.turretSpot[0] = spot[0];
        bot.turretSpot[1] = spot[1];
        bot.turretSpot[2] = nodeOrigin[2];
        if (!RequestPush(clientNum, bot.turretSpot, PriorityHear, "turret"))
        {
            return false;
        }
        bot.turretEntity = turret.entity;
        bot.turretPhase = TurretWalking;
        bot.turretPhaseTime = now;
        turretClaimUntil[turret.entity] = now + TurretStay::walkMs + TurretStay::stayMaxMs;
        BotLog("turret client %d heads for turret %d at %.0f %.0f %.0f", clientNum, turret.entity, turret.origin[0],
            turret.origin[1], turret.origin[2]);
        return true;
    }


    static void LookAtTurret(int clientNum, const PlayerView& self, BotInput& input, const MapTurret& turret)
    {
        const float toX = turret.origin[0] - self.eye[0];
        const float toY = turret.origin[1] - self.eye[1];
        const float toZ = turret.origin[2] - self.eye[2];
        const float flatUnits = std::sqrt(toX * toX + toY * toY);
        TurnView(clientNum, input, std::atan2(toY, toX) * radToDeg, -std::atan2(toZ, flatUnits) * radToDeg, "turret");
    }


    static void PulseUse(BotInput& input, int since, int now)
    {
        const int frame = (now - since) / serverFrameMs;
        if (frame % TurretStay::useFrames < TurretStay::usePressFrames)
        {
            input.buttons |= cmdButtonUse;
        }
    }


    bool RunTurret(int clientNum, const PlayerView& self, BotInput& input, int now)
    {
        BotState& bot = bots[clientNum];
        if (bot.turretPhase == TurretNone)
        {
            TryPlanTurret(clientNum, self, now);
            return false;
        }
        if (bot.turretPhase == TurretLeaving)
        {
            if (!IsOnTurret(clientNum))
            {
                EndTurret(clientNum, now, "got off");
                return false;
            }
            if (now - bot.turretPhaseTime > TurretStay::leaveMs)
            {
                bot.turretPhaseTime = now;
            }
            PulseUse(input, bot.turretPhaseTime, now);
            return true;
        }
        MapTurret turret = {};
        if (!TryGetMapTurret(bot.turretEntity, &turret))
        {
            EndTurret(clientNum, now, "it is gone");
            return false;
        }
        float feet[3];
        FeetOf(self, feet);
        const float spotDistance = std::sqrt(DistanceSq2D(feet, bot.turretSpot));
        const bool isOnSpotFloor = std::fabs(feet[2] - bot.turretSpot[2]) < TurretSearch::spotRiseUnits;

        if (bot.turretPhase == TurretWalking)
        {
            if (now - bot.turretPhaseTime > TurretStay::walkMs)
            {
                EndTurret(clientNum, now, "no way there");
                return false;
            }
            if (!turret.isFree)
            {
                EndTurret(clientNum, now, "someone else took it");
                return false;
            }
            const float spotEye[3] = { bot.turretSpot[0], bot.turretSpot[1], self.eye[2] };
            if (spotDistance > TurretSearch::approachUnits || !isOnSpotFloor || !SightLine(self.eye, spotEye, clientNum))
            {
                return false;
            }
            const float travelYaw = std::atan2(bot.turretSpot[1] - feet[1], bot.turretSpot[0] - feet[0]) * radToDeg;
            LookAtTurret(clientNum, self, input, turret);
            if (spotDistance < TurretSearch::spotReachUnits)
            {
                bot.turretPhase = TurretMounting;
                bot.turretPhaseTime = now;
                return true;
            }
            MoveTowards(travelYaw, input.angles[1], input);
            return true;
        }

        if (bot.turretPhase == TurretMounting)
        {
            if (IsOnTurret(clientNum))
            {
                bot.turretPhase = TurretMounted;
                bot.turretPhaseTime = now;
                bot.turretUntil = now + IrandMs(TurretStay::stayMinMs, TurretStay::stayMaxMs);
                BotLog("turret client %d is on turret %d", clientNum, bot.turretEntity);
                return true;
            }
            if (now - bot.turretPhaseTime > TurretStay::mountMs)
            {
                EndTurret(clientNum, now, "could not get on");
                return false;
            }
            LookAtTurret(clientNum, self, input, turret);
            if (spotDistance > TurretSearch::spotReachUnits * 0.5f)
            {
                const float travelYaw = std::atan2(bot.turretSpot[1] - feet[1], bot.turretSpot[0] - feet[0]) * radToDeg;
                MoveTowards(travelYaw, input.angles[1], input);
            }
            PulseUse(input, bot.turretPhaseTime, now);
            return true;
        }

        if (!IsOnTurret(clientNum))
        {
            EndTurret(clientNum, now, "off the turret");
            return false;
        }
        if (bot.turretPhase == TurretMounted)
        {
            if (now > bot.turretUntil || now - bot.turretPhaseTime > TurretStay::idleLeaveMs)
            {
                bot.turretPhase = TurretLeaving;
                bot.turretPhaseTime = now;
                return true;
            }
            float sweep = turret.halfArcDeg;
            if (sweep > TurretStay::sweepMaxDeg)
            {
                sweep = TurretStay::sweepMaxDeg;
            }
            const float phase = static_cast<float>(now % TurretStay::sweepPeriodMs) * (6.2831853f / static_cast<float>(TurretStay::sweepPeriodMs));
            TurnView(clientNum, input, turret.centerYaw + std::sin(phase) * sweep, 0.0f, "turret");
            return true;
        }
        return false;
    }


    bool WantsTurretUse(int clientNum)
    {
        const int phase = bots[clientNum].turretPhase;
        return phase == TurretMounting || phase == TurretLeaving;
    }


    void KeepTurretInput(int clientNum, const PlayerView& self, BotInput& input)
    {
        if (!IsOnTurret(clientNum))
        {
            return;
        }
        BotState& bot = bots[clientNum];
        const int now = ServerTimeMs();
        if (bot.turretPhase != TurretMounted && bot.turretPhase != TurretLeaving && bot.turretPhase != TurretMounting)
        {
            bot.turretPhase = TurretLeaving;
            bot.turretPhaseTime = now;
            BotLog("turret client %d is on a turret it did not choose, gets off", clientNum);
        }
        if (bot.turretPhase == TurretMounted)
        {
            if (bot.targetClient >= 0)
            {
                bot.turretPhaseTime = now;
            }
            float grenade[3];
            const bool isHitBlind = now < bot.hurtUntilTime && (bot.targetClient < 0 || bot.noTraceTime > 0);
            if (isHitBlind || TryGetGrenadeThreat(clientNum, self, grenade))
            {
                bot.turretPhase = TurretLeaving;
                bot.turretPhaseTime = now;
                BotLog("turret client %d gets off turret %d under fire", clientNum, bot.turretEntity);
            }
        }
        input.forward = 0;
        input.right = 0;
        input.weapon = 0;
        input.buttons &= cmdButtonAttack | cmdButtonAds;
        if (bot.turretPhase == TurretLeaving)
        {
            input.buttons &= ~cmdButtonAttack;
            PulseUse(input, bot.turretPhaseTime, now);
        }
    }
}
