#pragma once

namespace jb::bots
{
    struct Loadout;

    const char* BuildClassResponse(int clientNum);

    bool TryWriteLoadout(int clientNum, const Loadout& loadout);

    void ClearPlayerData(int clientNum);
}
