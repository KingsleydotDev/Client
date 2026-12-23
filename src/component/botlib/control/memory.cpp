#include "component/botlib/control/ai.hpp"
#include "component/botlib/control/humanholds.hpp"
#include "component/botlib/botcontrol.hpp"
#include "component/botlib/waypoints/waypoints.hpp"
#include <Windows.h>
#include <cmath>
#include <cstdio>

namespace jb::bots
{
    static char loadedMap[64] = "";


    struct HumanHoldPick
    {
        static constexpr int   cap          = 64;
        static constexpr float nodeUnits    = 64.0f;
        static constexpr float riseUnits    = 48.0f;
        static constexpr int   percent      = 65;
        static constexpr float yawJitterDeg = 12.0f;
        static constexpr int   tries        = 4;
    };

    struct HumanHold
    {
        float origin[3];
        float yaw;
        float weight;
        float crouchShare;
        float proneShare;
        bool isBad;
    };

    static HumanHold humanHolds[HumanHoldPick::cap] = {};
    static int humanHoldCount = 0;


    void LoadHumanHolds(const char* mapName)
    {
        humanHoldCount = 0;
        _snprintf_s(loadedMap, sizeof(loadedMap), _TRUNCATE, "%s", mapName);
        if (!*loadedMap)
        {
            return;
        }
        const HumanHoldSpot* spots = nullptr;
        int count = 0;
        if (!TryGetHumanHolds(mapName, &spots, &count))
        {
            BotLog("memory %s: no spots real players hold", mapName);
            return;
        }
        for (int k = 0; k < count && humanHoldCount < HumanHoldPick::cap; ++k)
        {
            HumanHold hold = {};
            hold.origin[0] = spots[k].origin[0];
            hold.origin[1] = spots[k].origin[1];
            hold.origin[2] = spots[k].origin[2];
            hold.yaw = spots[k].yaw;
            hold.weight = spots[k].weight;
            hold.crouchShare = spots[k].crouchShare;
            hold.proneShare = spots[k].proneShare;
            humanHolds[humanHoldCount] = hold;
            ++humanHoldCount;
        }
        BotLog("memory %s: %d spots real players hold", mapName, humanHoldCount);
    }


    int PickHumanHold(int clientNum, const float* around, float minUnits, float maxUnits, float* outLookYaw)
    {
        if (tuning.humanHolds == 0 || humanHoldCount == 0 || !waypoints::IsLoaded() || !RollPercent(HumanHoldPick::percent))
        {
            return -1;
        }
        const float minSq = minUnits * minUnits;
        const float maxSq = maxUnits * maxUnits;
        for (int attempt = 0; attempt < HumanHoldPick::tries; ++attempt)
        {
            float total = 0.0f;
            for (int k = 0; k < humanHoldCount; ++k)
            {
                const HumanHold& hold = humanHolds[k];
                const float distanceSq = DistanceSq2D(around, hold.origin);
                if (!hold.isBad && distanceSq >= minSq && distanceSq <= maxSq && !IsHoldSpotTaken(clientNum, hold.origin))
                {
                    total += hold.weight;
                }
            }
            if (total <= 0.0f)
            {
                return -1;
            }
            float roll = Flrand(0.0f, total);
            int chosen = -1;
            for (int k = 0; k < humanHoldCount; ++k)
            {
                const HumanHold& hold = humanHolds[k];
                const float distanceSq = DistanceSq2D(around, hold.origin);
                if (hold.isBad || distanceSq < minSq || distanceSq > maxSq || IsHoldSpotTaken(clientNum, hold.origin))
                {
                    continue;
                }
                chosen = k;
                roll -= hold.weight;
                if (roll <= 0.0f)
                {
                    break;
                }
            }
            if (chosen < 0)
            {
                return -1;
            }
            HumanHold& hold = humanHolds[chosen];
            const int node = waypoints::Nearest(hold.origin);
            if (node < 0)
            {
                hold.isBad = true;
                continue;
            }
            const float* nodeOrigin = waypoints::Origin(node);
            if (DistanceSq2D(nodeOrigin, hold.origin) > HumanHoldPick::nodeUnits * HumanHoldPick::nodeUnits
                || std::fabs(nodeOrigin[2] - hold.origin[2]) > HumanHoldPick::riseUnits)
            {
                hold.isBad = true;
                continue;
            }
            *outLookYaw = hold.yaw + Flrand(-HumanHoldPick::yawJitterDeg, HumanHoldPick::yawJitterDeg);
            bots[clientNum].humanHoldNode = node;
            bots[clientNum].humanCrouchShare = hold.crouchShare;
            bots[clientNum].humanProneShare = hold.proneShare;
            BotLog("holdspot client %d takes a spot real players hold at %.0f %.0f %.0f (node %d), facing %.0f", clientNum,
                hold.origin[0], hold.origin[1], hold.origin[2], node, hold.yaw);
            return node;
        }
        return -1;
    }


    void NoteKill(int victim, int killer, int)
    {
        if (!*loadedMap || victim < 0 || victim > clientLimit)
        {
            return;
        }
        if (killer < 0 || killer > clientLimit || killer == victim)
        {
            return;
        }
        bots[victim].lastAttacker = killer;
    }
}
