#pragma once

namespace jb::bots
{
    struct Identity
    {
        const char* name;
    };

    void LoadIdentities();

    Identity RollIdentity(const char* const* takenNames, int takenCount);
}
