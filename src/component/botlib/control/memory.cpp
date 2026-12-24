#include "component/botlib/control/ai.hpp"

namespace jb::bots
{
    void NoteKill(int victim, int killer, int)
    {
        if (victim < 0 || victim > clientLimit)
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
