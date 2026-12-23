#pragma once

#include "component/botlib/core.hpp"

namespace jb::bots
{
    void Install(int maxPlayers);
    void RunFrame();
    bool Think(client_t* client);
    int PmTypeOf(const gentity_s* self);
    void OnPlayerDie(const gentity_s* self, const gentity_s* attacker, int weapon, int pmTypeBefore);
}
