#include "component/botlib/control/loadout.hpp"
#include "component/botlib/control/loadouttable.hpp"
#include "component/botlib/control/state.hpp"

#include <cstdio>
#include <cstring>

namespace jb::bots
{
    enum AttachmentBit
    {
        attachSilencer = 1,
        attachRedDot = 2,
        attachAcog = 4,
        attachScope = 8,
    };

    struct WeaponName
    {
        const char* source;
        const char* qos;
        int attachments;
    };

    static const WeaponName weaponNames[] = {
        { "ump45", "saf45_mp", attachSilencer },
        { "p90", "calico_mp", attachSilencer | attachRedDot },
        { "type104", "mp5_mp", attachSilencer | attachAcog },
        { "ecr", "m4_mp", attachSilencer | attachRedDot | attachScope },
        { "scar", "scar_mp", attachSilencer | attachRedDot | attachAcog | attachScope },
        { "scar2", "vkp08_mp", attachSilencer | attachAcog | attachScope },
        { "asmk27", "aksu_mp", attachSilencer | attachRedDot | attachAcog },
        { "xm108", "aug_mp", attachSilencer },
        { "pulserifle", "aug_mp", attachSilencer },
        { "fal", "m14_mp", attachSilencer | attachRedDot | attachAcog },
        { "rpd", "m60e3_mp", attachSilencer | attachRedDot },
        { "m240", "m60e3_mp", attachSilencer | attachRedDot },
        { "glo", "m60e3_mp", attachSilencer | attachRedDot },
        { "cheytac", "wa2000_mp", attachSilencer },
        { "barrett", "wa2000_mp", attachSilencer },
        { "lasersniper", "wa2000_mp", attachSilencer },
        { "m21", "svd_dragunov_mp", attachSilencer },
        { "spas12", "s1300_pump_mp", attachRedDot },
        { "ksg", "s1300_pump_mp", attachRedDot },
        { "m1014", "s1300_auto_mp", attachSilencer },
        { "aa12", "s1300_auto_mp", attachSilencer },
        { "srm1216", "s1300_auto_mp", attachSilencer },
        { "beretta", "p99_mp", attachSilencer },
        { "glock", "glock_18_mp", attachSilencer },
        { "beretta393", "mac11_mp", attachSilencer },
        { "coltanaconda", "sw500_mp", attachAcog },
        { "m320", "p99_mp", 0 },
        { "stinger", "p99_mp", 0 },
    };

    struct NamePair
    {
        const char* source;
        const char* qos;
    };

    static const NamePair grenadeNames[] = {
        { "frag_grenade_mp", "frag_grenade_mp" },
        { "semtex_mp", "frag_grenade_mp" },
        { "claymore_mp", "proxmine_mp" },
        { "concussion_grenade", "concussion_grenade_mp" },
        { "flash_grenade", "flash_grenade_mp" },
        { "gas_grenade", "tear_grenade_mp" },
    };

    static const NamePair perkNames[] = {
        { "specialty_fastreload", "specialty_faster_reload" },
        { "specialty_scavenger", "specialty_extra_ammo" },
        { "specialty_bulletaccuracy", "specialty_off_the_cuff" },
        { "specialty_quieter", "specialty_silent_footsteps" },
        { "specialty_detectexplosive", "specialty_explosive_awareness" },
        { "specialty_twoprimaries", "specialty_massive_arsenal" },
    };


    template <int N>
    static const char* Translate(const NamePair (&table)[N], const char* source)
    {
        for (const NamePair& entry : table)
        {
            if (source && std::strcmp(entry.source, source) == 0)
            {
                return entry.qos;
            }
        }
        return nullptr;
    }


    static int AttachmentOf(const char* source)
    {
        if (!source)
        {
            return 0;
        }
        if (std::strcmp(source, "silencer") == 0)
        {
            return attachSilencer;
        }
        if (std::strcmp(source, "reflex") == 0)
        {
            return attachRedDot;
        }
        if (std::strcmp(source, "acog") == 0)
        {
            return attachAcog;
        }
        if (std::strcmp(source, "thermal") == 0)
        {
            return attachScope;
        }
        return 0;
    }


    static bool TryBuildWeapon(const char* source, const char* first, const char* second, char* out, std::size_t outSize)
    {
        for (const WeaponName& entry : weaponNames)
        {
            if (!source || std::strcmp(entry.source, source) != 0)
            {
                continue;
            }
            const int wanted = (AttachmentOf(first) | AttachmentOf(second)) & entry.attachments;
            const char* silencer = "";
            if ((wanted & attachSilencer) != 0)
            {
                silencer = "_silencer";
            }
            const char* optic = "";
            if ((wanted & attachRedDot) != 0)
            {
                optic = "_red_dot";
            }
            else if ((wanted & attachAcog) != 0)
            {
                optic = "_acog";
            }
            else if ((wanted & attachScope) != 0)
            {
                optic = "_scope";
            }
            _snprintf_s(out, outSize, _TRUNCATE, "%s%s%s", entry.qos, silencer, optic);
            return true;
        }
        return false;
    }


    static bool TryBuildResponse(const Loadout& loadout, char* out, std::size_t outSize)
    {
        char primary[64];
        char sidearm[64];
        if (!TryBuildWeapon(loadout.primary, loadout.primaryAttachment, loadout.primaryAttachment2, primary, sizeof(primary))
            || !TryBuildWeapon(loadout.secondary, loadout.secondaryAttachment, loadout.secondaryAttachment2, sidearm,
                sizeof(sidearm)))
        {
            return false;
        }

        char grenades[128] = "";
        const char* const grenadePicks[] = { loadout.lethal, loadout.tactical, loadout.equipment };
        for (const char* source : grenadePicks)
        {
            const char* name = Translate(grenadeNames, source);
            if (!name)
            {
                continue;
            }
            const std::size_t used = std::strlen(grenades);
            _snprintf_s(grenades + used, sizeof(grenades) - used, _TRUNCATE, "%s%s=1", used ? "+" : "", name);
        }

        const char* perks[] = { loadout.perk1, loadout.perk2, loadout.perk3 };
        if (loadout.perk2 && std::strcmp(loadout.perk2, twoPrimariesPerk) == 0)
        {
            perks[0] = loadout.perk2;
            perks[1] = loadout.perk1;
        }
        const char* gadgets[2] = {};
        int gadgetCount = 0;
        for (const char* source : perks)
        {
            const char* name = Translate(perkNames, source);
            if (name && gadgetCount < 2)
            {
                gadgets[gadgetCount] = name;
                ++gadgetCount;
            }
        }

        _snprintf_s(out, outSize, _TRUNCATE, "class/default_mp/primary/%s/sidearm/%s%s%s/skin/SKIN_GENERIC_ONE%s%s%s%s",
            primary, sidearm, grenades[0] ? "/gren/" : "", grenades,
            gadgets[0] ? "/gadget1/" : "", gadgets[0] ? gadgets[0] : "",
            gadgets[1] ? "/gadget2/" : "", gadgets[1] ? gadgets[1] : "");
        return true;
    }


    const char* BuildClassResponse(int clientNum)
    {
        static char response[512];
        if (clientNum < 0 || clientNum > clientLimit
            || !TryBuildResponse(bots[clientNum].loadout, response, sizeof(response)))
        {
            return "class/default_mp/primary/saf45_mp/sidearm/p99_mp/gren/flash_grenade_mp=1/skin/SKIN_GENERIC_ONE";
        }
        return response;
    }


    bool TryWriteLoadout(int clientNum, const Loadout& loadout)
    {
        char response[512];
        if (!TryBuildResponse(loadout, response, sizeof(response)))
        {
            BotLog("loadout client %d has no QoS equivalent for %s / %s", clientNum, loadout.primary ? loadout.primary : "(null)",
                loadout.secondary ? loadout.secondary : "(null)");
            return false;
        }
        return true;
    }


    void ClearPlayerData(int)
    {
    }
}
