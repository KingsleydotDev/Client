#pragma once

#include <cstddef>

#include "component/botlib/jb.hpp"

namespace jb::bots
{
    int DesiredBotCount();

    int DesiredFillCount();

    int ReadDvar(const dvar_t* dvar);
    unsigned int NextRand();
    void BotLog(const char* format, ...);
    const char* TuningHelp(const char* name);

    struct TuningInfo
    {
        const char* name;
        int minValue;
        int maxValue;
        const char* help;
        dvar_t* dvar;
    };

    int TuningCount();
    TuningInfo TuningAt(int index);

    bool BotsPath(const char* file, char* out, std::size_t outSize);
    bool TryGetWaypointsPath(const char* mapName, const char* file, char* out, std::size_t outSize);

    int NearestBotPath(const float* origin, const short** outPath, int* outLength, int* outIndex);
}
