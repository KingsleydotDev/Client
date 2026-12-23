#include "component/botlib/control/ai.hpp"
#include "component/botlib/control/objectives.hpp"
#include "component/botlib/waypoints/waypoints.hpp"
#include <cmath>
#include <cstring>

namespace jb::bots
{
    struct MapSpawns
    {
        static constexpr int   cap          = 256;
        static constexpr float teamCapUnits = 2500.0f;
        static constexpr float jitterUnits  = 400.0f;
    };


    struct SkyScan
    {
        static constexpr int   nodesPerFrame = 250;
        static constexpr float probeLift     = 32.0f;
        static constexpr float probeReach    = 8000.0f;
    };

    struct SpawnPoint
    {
        float origin[3];
        int team;
        bool isStart;
    };

    static SpawnPoint spawns[MapSpawns::cap] = {};
    static int spawnCount = 0;
    static bool hasScannedSpawns = false;
    static char spawnGametype[16] = "";

    static unsigned char skyBits[waypoints::nodeCap / 8 + 1] = {};
    static int skyNextNode = 0;
    static int skyNodeCount = 0;
    static bool hasSky = false;


    static const char* SpawnPrefixFor(Gametype gametype)
    {
        switch (gametype)
        {
        case GametypeWar:
        case GametypeKoth:
            return "mp_tdm_spawn";
        case GametypeDom:
            return "mp_dom_spawn";
        case GametypeCtf:
            return "mp_ctf_spawn";
        case GametypeSab:
            return "mp_sab_spawn";
        default:
            return nullptr;
        }
    }


    static void ScanSpawns()
    {
        spawnCount = 0;
        hasScannedSpawns = true;
        const char* prefix = SpawnPrefixFor(CurrentGametype());
        if (!prefix)
        {
            return;
        }
        const std::size_t prefixLength = std::strlen(prefix);
        const gentity_s* entities = g_entities;
        for (int number = 0; number < gentityMaxEntities && spawnCount < MapSpawns::cap; ++number)
        {
            const gentity_s* entity = &entities[number];
            const unsigned short classId = entity->classname;
            if (!classId)
            {
                continue;
            }
            const char* classname = SL_ConvertToString(classId);
            if (!classname || std::strncmp(classname, prefix, prefixLength) != 0)
            {
                continue;
            }
            const char* rest = classname + prefixLength;
            SpawnPoint& spawn = spawns[spawnCount];
            spawn.team = 0;
            if (std::strstr(rest, "_axis"))
            {
                spawn.team = 1;
            }
            else if (std::strstr(rest, "_allies"))
            {
                spawn.team = 2;
            }
            spawn.isStart = std::strstr(rest, "_start") != nullptr;
            const float* origin = entity->r.currentOrigin;
            spawn.origin[0] = origin[0];
            spawn.origin[1] = origin[1];
            spawn.origin[2] = origin[2];
            ++spawnCount;
        }
        BotLog("mapinfo: %d spawn point(s) for %s", spawnCount, GametypeName());
    }


    static bool IsUnderOpenSky(const float* point)
    {
        const float start[3] = { point[0], point[1], point[2] + SkyScan::probeLift };
        const float end[3] = { point[0], point[1], point[2] + SkyScan::probeReach };
        const Bounds bounds = { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };
        const IgnoreEntParams ignore = { -1, -1, false, false, false, false };
        trace_t trace = {};
        SV_Trace(&trace, start, end, &bounds, &ignore, maskSight, 0, nullptr, 1);
        if (trace.fraction >= 1.0f)
        {
            return true;
        }
        return (trace.surfaceFlags & surfaceSky) != 0;
    }


    static void StepSky()
    {
        if (hasSky || !waypoints::IsLoaded())
        {
            return;
        }
        if (skyNextNode == 0)
        {
            skyNodeCount = waypoints::Count();
            std::memset(skyBits, 0, sizeof(skyBits));
        }
        int done = 0;
        while (skyNextNode < skyNodeCount && done < SkyScan::nodesPerFrame)
        {
            const int node = skyNextNode;
            ++skyNextNode;
            if (waypoints::ChildCount(node) == 0)
            {
                continue;
            }
            ++done;
            if (IsUnderOpenSky(waypoints::Origin(node)))
            {
                skyBits[node >> 3] = static_cast<unsigned char>(skyBits[node >> 3] | (1 << (node & 7)));
            }
        }
        if (skyNextNode >= skyNodeCount)
        {
            hasSky = true;
            int open = 0;
            for (int node = 0; node < skyNodeCount; ++node)
            {
                if ((skyBits[node >> 3] & (1 << (node & 7))) != 0)
                {
                    ++open;
                }
            }
            BotLog("mapinfo: %d of %d nodes under open sky", open, skyNodeCount);
        }
    }


    void RefreshMapInfo()
    {
        if (std::strcmp(spawnGametype, GametypeName()) != 0)
        {
            std::strncpy(spawnGametype, GametypeName(), sizeof(spawnGametype) - 1);
            spawnGametype[sizeof(spawnGametype) - 1] = 0;
            hasScannedSpawns = false;
        }
        if (!hasScannedSpawns && CurrentGametype() != GametypeUnknown)
        {
            ScanSpawns();
        }
        StepSky();
    }


    void ForgetMapInfo()
    {
        spawnCount = 0;
        hasScannedSpawns = false;
        spawnGametype[0] = 0;
        skyNextNode = 0;
        skyNodeCount = 0;
        hasSky = false;
    }


    bool HasSkyInfo()
    {
        return hasSky;
    }


    bool IsNodeUnderSky(int node)
    {
        if (!hasSky || node < 0 || node >= skyNodeCount)
        {
            return false;
        }
        return (skyBits[node >> 3] & (1 << (node & 7))) != 0;
    }


    bool TryGetEnemySpawnGoal(const PlayerView& self, float* out)
    {
        if (spawnCount == 0 || self.team == 0)
        {
            return false;
        }
        int enemyTeam = 1;
        if (self.team == 1)
        {
            enemyTeam = 2;
        }
        const bool isOpening = IsOpening(ServerTimeMs());
        const int numClients = svs_numClients;
        bool hasStarts = false;
        for (int i = 0; i < spawnCount; ++i)
        {
            if (spawns[i].isStart && spawns[i].team == enemyTeam)
            {
                hasStarts = true;
            }
        }
        const bool wantsStart = isOpening && hasStarts;

        int best = -1;
        float bestScore = 0.0f;
        for (int i = 0; i < spawnCount; ++i)
        {
            const SpawnPoint& spawn = spawns[i];
            if ((spawn.team != 0 && spawn.team != enemyTeam) || spawn.isStart != wantsStart)
            {
                continue;
            }
            float nearestMate = MapSpawns::teamCapUnits;
            for (int k = 0; k < numClients && k <= clientLimit; ++k)
            {
                const PlayerView other = ReadPlayerView(k);
                if (!other.isPlaying || other.team != self.team)
                {
                    continue;
                }
                float otherFeet[3];
                FeetOf(other, otherFeet);
                const float distance = std::sqrt(DistanceSq2D(otherFeet, spawn.origin));
                if (distance < nearestMate)
                {
                    nearestMate = distance;
                }
            }
            const float score = nearestMate + Flrand(0.0f, MapSpawns::jitterUnits);
            if (best < 0 || score > bestScore)
            {
                best = i;
                bestScore = score;
            }
        }
        if (best < 0)
        {
            return false;
        }
        out[0] = spawns[best].origin[0];
        out[1] = spawns[best].origin[1];
        out[2] = spawns[best].origin[2];
        return true;
    }
}
