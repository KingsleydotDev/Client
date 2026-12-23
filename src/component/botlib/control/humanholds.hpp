#pragma once

namespace jb::bots
{
    struct HumanHoldSpot
    {
        float origin[3];
        float yaw;
        float weight;
        float crouchShare;
        float proneShare;
    };

    bool TryGetHumanHolds(const char* mapName, const HumanHoldSpot** outSpots, int* outCount);
}
