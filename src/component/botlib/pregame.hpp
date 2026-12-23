#pragma once

namespace jb::bots
{
    struct Identity
    {
        const char* name;
        int rank;
        int prestige;
    };

    void LoadIdentities();

    Identity IdentityFor(int ordinal);

    Identity RollIdentity(const char* const* takenNames, int takenCount);
}
