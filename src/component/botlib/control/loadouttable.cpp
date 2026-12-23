#include "component/botlib/control/loadouttable.hpp"

namespace jb::bots
{
    template <typename T, int N>
    static constexpr int CountOf(const T (&)[N])
    {
        return N;
    }

    static const KillstreakSet streakSets[] = { { { "none", "none", "none" } } };
    static const KillstreakSet supportStreakSets[] = { { { "none", "none", "none" } } };

    static const WeaponPick rusherPrimaries[] = {
        { "ump45", 35, false, { { "hrof", "silencer", 35 }, { "silencer", "none", 25 }, { "fmj", "reflex", 20 }, { "hrof", "reflex", 20 } } },
        { "p90", 30, false, { { "hrof", "silencer", 35 }, { "hrof", "none", 25 }, { "reflex", "silencer", 25 }, { "xmags", "none", 15 } } },
        { "type104", 35, false, { { "silencer", "none", 30 }, { "hrof", "silencer", 30 }, { "reflex", "xmags", 25 }, { "astock", "none", 15 } } },
    };
    static const WeaponPick rusherSecondaries[] = {
        { "spas12", 20, true, { { "grip", "none", 50 }, { "none", "none", 30 }, { "reflex", "none", 20 }, { nullptr, nullptr, 0 } } },
        { "aa12", 15, true, { { "grip", "none", 40 }, { "xmags", "none", 35 }, { "none", "none", 25 }, { nullptr, nullptr, 0 } } },
        { "ksg", 10, true, { { "reflex", "none", 50 }, { "none", "none", 50 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "glock", 20, false, { { "akimbo", "none", 60 }, { "silencer", "xmags", 40 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "beretta393", 15, false, { { "akimbo", "none", 55 }, { "silencer", "none", 45 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "beretta", 20, false, { { "akimbo", "none", 40 }, { "tactical", "none", 30 }, { "none", "none", 30 }, { nullptr, nullptr, 0 } } },
    };
    static const NamePick rusherLethals[] = { { "semtex_mp", 40 }, { "throwingknife_mp", 35 }, { "frag_grenade_mp", 25 } };
    static const NamePick rusherEquipment[] = { { "c4_mp", 60 }, { "claymore_mp", 40 } };
    static const NamePick rusherPerk1[] = { { "specialty_longersprint", 60 }, { "specialty_fastreload", 40 } };
    static const NamePick rusherPerk2[] = { { "specialty_quickdraw", 45 }, { "specialty_coldblooded", 30 }, { "specialty_flakjacket", 25 } };
    static const NamePick rusherPerk3[] = { { "specialty_quieter", 50 }, { "specialty_fastadsmove", 30 }, { "specialty_bulletaccuracy", 20 } };
    static const NamePick rusherTacticals[] = { { "concussion_grenade", 40 }, { "flash_grenade", 30 }, { "gas_grenade", 15 }, { "emp_grenade", 15 } };

    static const WeaponPick slayerPrimaries[] = {
        { "ecr", 18, false, { { "reflex", "silencer", 30 }, { "match", "reflex", 30 }, { "acog", "none", 20 }, { "none", "none", 20 } } },
        { "scar2", 16, false, { { "silencer", "none", 30 }, { "reflex", "none", 30 }, { "match", "reflex", 25 }, { "acog", "none", 15 } } },
        { "scar", 14, false, { { "reflex", "silencer", 35 }, { "reflex", "none", 30 }, { "none", "none", 20 }, { "fmj", "none", 15 } } },
        { "xm108", 12, false, { { "reflex", "none", 35 }, { "silencer", "none", 35 }, { "xmags", "none", 30 }, { nullptr, nullptr, 0 } } },
        { "asmk27", 14, false, { { "reflex", "none", 30 }, { "plusone", "none", 30 }, { "acog", "none", 20 }, { "silencer", "none", 20 } } },
        { "fal", 10, false, { { "acog", "none", 35 }, { "reflex", "none", 35 }, { "match", "silencer", 30 }, { nullptr, nullptr, 0 } } },
        { "pulserifle", 8, false, { { "acog", "xmags", 50 }, { "reflex", "none", 30 }, { "none", "none", 20 }, { nullptr, nullptr, 0 } } },
    };
    static const WeaponPick slayerSecondaries[] = {
        { "beretta", 25, false, { { "none", "none", 40 }, { "tactical", "none", 30 }, { "akimbo", "none", 30 }, { nullptr, nullptr, 0 } } },
        { "coltanaconda", 15, false, { { "none", "none", 60 }, { "tactical", "none", 40 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "glock", 15, false, { { "akimbo", "none", 50 }, { "silencer", "none", 50 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "beretta393", 15, false, { { "silencer", "none", 40 }, { "none", "none", 35 }, { "akimbo", "none", 25 }, { nullptr, nullptr, 0 } } },
        { "spas12", 10, true, { { "grip", "none", 60 }, { "none", "none", 40 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
    };
    static const NamePick slayerLethals[] = { { "frag_grenade_mp", 40 }, { "semtex_mp", 35 }, { "throwingknife_mp", 25 } };
    static const NamePick slayerEquipment[] = { { "claymore_mp", 50 }, { "c4_mp", 50 } };
    static const NamePick slayerPerk1[] = { { "specialty_fastreload", 55 }, { "specialty_scavenger", 30 }, { "specialty_longersprint", 15 } };
    static const NamePick slayerPerk2[] = { { "specialty_hardline", 35 }, { "specialty_coldblooded", 35 }, { "specialty_quickdraw", 30 } };
    static const NamePick slayerPerk3[] = { { "specialty_bulletaccuracy", 35 }, { "specialty_quieter", 35 }, { "specialty_fastadsmove", 30 } };
    static const NamePick slayerTacticals[] = { { "flash_grenade", 35 }, { "concussion_grenade", 35 }, { "lidar_grenade", 15 }, { "emp_grenade", 15 } };

    static const WeaponPick anchorPrimaries[] = {
        { "rpd", 22, false, { { "grip", "none", 35 }, { "grip", "reflex", 25 }, { "acog", "none", 20 }, { "hrof", "none", 20 } } },
        { "m240", 18, false, { { "grip", "none", 35 }, { "acog", "grip", 25 }, { "reflex", "none", 20 }, { "xmags", "none", 20 } } },
        { "glo", 14, false, { { "reflex", "none", 40 }, { "acog", "none", 30 }, { "hrof", "none", 30 }, { nullptr, nullptr, 0 } } },
        { "ecr", 14, false, { { "acog", "none", 40 }, { "acog", "match", 30 }, { "reflex", "none", 30 }, { nullptr, nullptr, 0 } } },
        { "scar", 14, false, { { "acog", "none", 40 }, { "reflex", "none", 35 }, { "none", "none", 25 }, { nullptr, nullptr, 0 } } },
        { "fal", 10, false, { { "acog", "none", 50 }, { "acog", "match", 50 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
    };
    static const WeaponPick anchorSecondaries[] = {
        { "beretta", 35, false, { { "none", "none", 50 }, { "tactical", "none", 30 }, { "akimbo", "none", 20 }, { nullptr, nullptr, 0 } } },
        { "coltanaconda", 25, false, { { "none", "none", 70 }, { "tactical", "none", 30 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "beretta393", 15, false, { { "none", "none", 60 }, { "reflex", "none", 40 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "spas12", 15, true, { { "grip", "none", 50 }, { "none", "none", 50 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
    };
    static const NamePick anchorLethals[] = { { "frag_grenade_mp", 60 }, { "semtex_mp", 40 } };
    static const NamePick anchorEquipment[] = { { "claymore_mp", 70 }, { "c4_mp", 30 } };
    static const NamePick anchorPerk1[] = { { "specialty_scavenger", 55 }, { "specialty_fastreload", 45 } };
    static const NamePick anchorPerk2[] = { { "specialty_hardline", 40 }, { "specialty_coldblooded", 30 }, { "specialty_flakjacket", 30 } };
    static const NamePick anchorPerk3[] = { { "specialty_bulletaccuracy", 40 }, { "specialty_detectexplosive", 30 }, { "specialty_fastadsmove", 30 } };
    static const NamePick anchorTacticals[] = { { "concussion_grenade", 40 }, { "flash_grenade", 25 }, { "lidar_grenade", 20 }, { "gas_grenade", 15 } };

    static const WeaponPick flankerPrimaries[] = {
        { "ump45", 22, false, { { "silencer", "none", 60 }, { "hrof", "silencer", 40 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "ecr", 18, false, { { "silencer", "none", 60 }, { "reflex", "silencer", 40 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "scar2", 14, false, { { "silencer", "none", 70 }, { "silencer", "xmags", 30 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "xm108", 12, false, { { "silencer", "none", 80 }, { "reflex", "silencer", 20 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "p90", 14, false, { { "silencer", "none", 70 }, { "silencer", "xmags", 30 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "type104", 10, false, { { "silencer", "none", 80 }, { "astock", "silencer", 20 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
    };
    static const WeaponPick flankerSecondaries[] = {
        { "beretta", 35, false, { { "silencer", "none", 50 }, { "akimbo", "none", 25 }, { "tactical", "none", 25 }, { nullptr, nullptr, 0 } } },
        { "glock", 20, false, { { "silencer", "none", 60 }, { "akimbo", "none", 40 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "beretta393", 20, false, { { "silencer", "none", 70 }, { "none", "none", 30 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "coltanaconda", 10, false, { { "tactical", "none", 50 }, { "none", "none", 50 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
    };
    static const NamePick flankerLethals[] = { { "throwingknife_mp", 40 }, { "semtex_mp", 35 }, { "frag_grenade_mp", 25 } };
    static const NamePick flankerEquipment[] = { { "claymore_mp", 50 }, { "c4_mp", 50 } };
    static const NamePick flankerPerk1[] = { { "specialty_longersprint", 50 }, { "specialty_fastreload", 30 }, { "specialty_blindeye", 20 } };
    static const NamePick flankerPerk2[] = { { "specialty_coldblooded", 65 }, { "specialty_quickdraw", 35 } };
    static const NamePick flankerPerk3[] = { { "specialty_quieter", 70 }, { "specialty_fastadsmove", 30 } };
    static const NamePick flankerTacticals[] = { { "flash_grenade", 40 }, { "concussion_grenade", 30 }, { "emp_grenade", 30 } };

    static const WeaponPick sniperPrimaries[] = {
        { "cheytac", 40, false, { { "xmags", "none", 50 }, { "fmj", "xmags", 30 }, { "acog", "none", 20 }, { nullptr, nullptr, 0 } } },
        { "barrett", 25, false, { { "xmags", "none", 50 }, { "fmj", "none", 30 }, { "silencer", "none", 20 }, { nullptr, nullptr, 0 } } },
        { "m21", 20, false, { { "xmags", "none", 50 }, { "fmj", "xmags", 30 }, { "silencer", "none", 20 }, { nullptr, nullptr, 0 } } },
        { "lasersniper", 15, false, { { "xmags", "none", 60 }, { "none", "none", 40 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
    };
    static const WeaponPick sniperSecondaries[] = {
        { "beretta", 35, false, { { "akimbo", "none", 50 }, { "tactical", "none", 30 }, { "none", "none", 20 }, { nullptr, nullptr, 0 } } },
        { "coltanaconda", 30, false, { { "none", "none", 45 }, { "akimbo", "none", 35 }, { "tactical", "none", 20 }, { nullptr, nullptr, 0 } } },
        { "beretta393", 20, false, { { "akimbo", "none", 50 }, { "none", "none", 50 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "glock", 15, false, { { "akimbo", "none", 60 }, { "none", "none", 40 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
    };
    static const NamePick sniperLethals[] = { { "throwingknife_mp", 100 } };
    static const NamePick sniperEquipment[] = { { "claymore_mp", 60 }, { "c4_mp", 40 } };
    static const NamePick sniperPerk1[] = { { "specialty_fastreload", 93 }, { "specialty_longersprint", 7 } };
    static const NamePick sniperPerk2[] = { { "specialty_quickdraw", 80 }, { "specialty_hardline", 20 } };
    static const NamePick sniperPerk3[] = { { "specialty_bulletaccuracy", 70 }, { "specialty_fastadsmove", 30 } };
    static const NamePick sniperTacticals[] = { { "concussion_grenade", 65 }, { "flash_grenade", 35 } };

    static const WeaponPick supportPrimaries[] = {
        { "rpd", 22, false, { { "grip", "none", 40 }, { "grip", "reflex", 35 }, { "silencer", "none", 25 }, { nullptr, nullptr, 0 } } },
        { "m240", 16, false, { { "grip", "none", 45 }, { "acog", "none", 30 }, { "reflex", "none", 25 }, { nullptr, nullptr, 0 } } },
        { "glo", 12, false, { { "reflex", "none", 50 }, { "acog", "none", 50 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "ecr", 15, false, { { "gl", "none", 35 }, { "gl", "reflex", 35 }, { "silencer", "none", 30 }, { nullptr, nullptr, 0 } } },
        { "scar", 13, false, { { "gl", "none", 40 }, { "acog", "gl", 30 }, { "reflex", "none", 30 }, { nullptr, nullptr, 0 } } },
        { "asmk27", 12, false, { { "gl", "none", 35 }, { "gl", "reflex", 35 }, { "silencer", "none", 30 }, { nullptr, nullptr, 0 } } },
    };
    static const WeaponPick supportSecondaries[] = {
        { "beretta", 30, false, { { "none", "none", 50 }, { "tactical", "none", 30 }, { "akimbo", "none", 20 }, { nullptr, nullptr, 0 } } },
        { "coltanaconda", 15, false, { { "none", "none", 60 }, { "tactical", "none", 40 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "spas12", 15, true, { { "grip", "none", 50 }, { "none", "none", 50 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "aa12", 10, true, { { "grip", "none", 50 }, { "none", "none", 50 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "stinger", 20, false, { { "none", "none", 100 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
    };
    static const NamePick supportLethals[] = { { "frag_grenade_mp", 50 }, { "semtex_mp", 30 }, { "throwingknife_mp", 20 } };
    static const NamePick supportEquipment[] = { { "claymore_mp", 60 }, { "c4_mp", 40 } };
    static const NamePick supportPerk1[] = { { "specialty_scavenger", 60 }, { "specialty_fastreload", 40 } };
    static const NamePick supportPerk2[] = { { "specialty_hardline", 45 }, { "specialty_flakjacket", 30 }, { "specialty_coldblooded", 25 } };
    static const NamePick supportPerk3[] = { { "specialty_detectexplosive", 35 }, { "specialty_bulletaccuracy", 35 }, { "specialty_fastadsmove", 30 } };
    static const NamePick supportTacticals[] = { { "concussion_grenade", 35 }, { "flash_grenade", 25 }, { "lidar_grenade", 20 }, { "emp_grenade", 20 } };

    static const WeaponPick sniperLobbyPrimaries[] = {
        { "cheytac", 100, false, { { "xmags", "none", 100 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
    };
    static const WeaponPick sniperLobbySecondaries[] = {
        { "beretta", 40, false, { { "akimbo", "none", 70 }, { "tactical", "none", 30 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "coltanaconda", 25, false, { { "none", "none", 50 }, { "akimbo", "none", 30 }, { "tactical", "none", 20 }, { nullptr, nullptr, 0 } } },
        { "beretta393", 20, false, { { "akimbo", "none", 60 }, { "none", "none", 40 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "glock", 15, false, { { "akimbo", "none", 60 }, { "none", "none", 40 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
    };
    static const NamePick sniperLobbyLethals[] = { { "throwingknife_mp", 100 } };
    static const NamePick sniperLobbyEquipment[] = { { "claymore_mp", 100 } };
    static const NamePick sniperLobbyPerk1[] = { { "specialty_fastreload", 93 }, { "specialty_longersprint", 7 } };
    static const NamePick sniperLobbyPerk2[] = { { "specialty_quickdraw", 100 } };
    static const NamePick sniperLobbyPerk3[] = { { "specialty_bulletaccuracy", 100 } };
    static const NamePick sniperLobbyTacticals[] = { { "concussion_grenade", 75 }, { "flash_grenade", 25 } };

    static const WeaponPick tuberPrimaries[] = {
        { "ecr", 20, false, { { "gl", "none", 70 }, { "gl", "reflex", 30 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "scar2", 16, false, { { "gl", "none", 70 }, { "gl", "reflex", 30 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "asmk27", 16, false, { { "gl", "none", 70 }, { "gl", "reflex", 30 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "scar", 14, false, { { "gl", "none", 100 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "fal", 12, false, { { "gl", "none", 100 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "xm108", 12, false, { { "gl", "none", 100 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "pulserifle", 10, false, { { "gl", "none", 100 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
    };
    static const WeaponPick tuberSecondaries[] = {
        { "m320", 70, false, { { "none", "none", 100 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "beretta", 30, false, { { "none", "none", 60 }, { "tactical", "none", 40 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
    };
    static const NamePick tuberLethals[] = { { "frag_grenade_mp", 50 }, { "semtex_mp", 50 } };
    static const NamePick tuberEquipment[] = { { "claymore_mp", 60 }, { "c4_mp", 40 } };
    static const NamePick tuberPerk1[] = { { "specialty_scavenger", 100 } };
    static const NamePick tuberPerk2[] = { { "specialty_flakjacket", 70 }, { "specialty_hardline", 30 } };
    static const NamePick tuberPerk3[] = { { "specialty_bulletaccuracy", 40 }, { "specialty_quieter", 30 }, { "specialty_fastadsmove", 30 } };
    static const NamePick tuberTacticals[] = { { "concussion_grenade", 60 }, { "flash_grenade", 40 } };

    static const WeaponPick kniferPrimaries[] = {
        { "ump45", 40, false, { { "silencer", "none", 100 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "p90", 30, false, { { "silencer", "none", 100 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "spas12", 30, false, { { "grip", "none", 50 }, { "none", "none", 50 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
    };
    static const WeaponPick kniferSecondaries[] = {
        { "beretta", 60, false, { { "tactical", "none", 100 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "coltanaconda", 40, false, { { "tactical", "none", 100 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
    };
    static const NamePick kniferLethals[] = { { "throwingknife_mp", 70 }, { "semtex_mp", 30 } };
    static const NamePick kniferEquipment[] = { { "c4_mp", 50 }, { "claymore_mp", 50 } };
    static const NamePick kniferPerk1[] = { { "specialty_longersprint", 100 } };
    static const NamePick kniferPerk2[] = { { "specialty_coldblooded", 60 }, { "specialty_quickdraw", 40 } };
    static const NamePick kniferPerk3[] = { { "specialty_quieter", 100 } };
    static const NamePick kniferTacticals[] = { { "concussion_grenade", 70 }, { "flash_grenade", 30 } };

    static const WeaponPick shotgunnerPrimaries[] = {
        { "ump45", 40, false, { { "silencer", "none", 60 }, { "none", "none", 40 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "ecr", 30, false, { { "none", "none", 60 }, { "silencer", "none", 40 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "scar", 30, false, { { "reflex", "none", 50 }, { "none", "none", 50 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
    };
    static const WeaponPick shotgunnerSecondaries[] = {
        { "spas12", 30, true, { { "grip", "none", 50 }, { "none", "none", 50 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "aa12", 25, true, { { "grip", "none", 40 }, { "xmags", "none", 35 }, { "none", "none", 25 }, { nullptr, nullptr, 0 } } },
        { "m1014", 25, true, { { "grip", "none", 50 }, { "reflex", "none", 50 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "ksg", 10, true, { { "reflex", "none", 60 }, { "none", "none", 40 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "srm1216", 10, true, { { "reflex", "none", 50 }, { "none", "none", 50 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
    };
    static const NamePick shotgunnerLethals[] = { { "semtex_mp", 50 }, { "throwingknife_mp", 30 }, { "frag_grenade_mp", 20 } };
    static const NamePick shotgunnerEquipment[] = { { "c4_mp", 50 }, { "claymore_mp", 50 } };
    static const NamePick shotgunnerPerk1[] = { { "specialty_longersprint", 60 }, { "specialty_fastreload", 40 } };
    static const NamePick shotgunnerPerk2[] = { { "specialty_twoprimaries", 100 } };
    static const NamePick shotgunnerPerk3[] = { { "specialty_quieter", 40 }, { "specialty_bulletaccuracy", 30 }, { "specialty_fastadsmove", 30 } };
    static const NamePick shotgunnerTacticals[] = { { "concussion_grenade", 60 }, { "flash_grenade", 40 } };

    static const WeaponPick camperPrimaries[] = {
        { "rpd", 22, false, { { "grip", "none", 40 }, { "acog", "none", 30 }, { "thermal", "none", 30 }, { nullptr, nullptr, 0 } } },
        { "m240", 18, false, { { "grip", "none", 45 }, { "acog", "none", 30 }, { "thermal", "none", 25 }, { nullptr, nullptr, 0 } } },
        { "glo", 14, false, { { "thermal", "none", 35 }, { "acog", "none", 35 }, { "reflex", "none", 30 }, { nullptr, nullptr, 0 } } },
        { "scar", 16, false, { { "acog", "none", 40 }, { "thermal", "none", 35 }, { "silencer", "none", 25 }, { nullptr, nullptr, 0 } } },
        { "ecr", 14, false, { { "acog", "silencer", 40 }, { "thermal", "none", 35 }, { "acog", "none", 25 }, { nullptr, nullptr, 0 } } },
        { "ump45", 16, false, { { "silencer", "none", 70 }, { "none", "none", 30 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
    };
    static const WeaponPick camperSecondaries[] = {
        { "spas12", 30, true, { { "grip", "none", 50 }, { "none", "none", 50 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "beretta", 30, false, { { "none", "none", 60 }, { "tactical", "none", 40 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "coltanaconda", 20, false, { { "none", "none", 60 }, { "tactical", "none", 40 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "stinger", 20, false, { { "none", "none", 100 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
    };
    static const NamePick camperLethals[] = { { "frag_grenade_mp", 60 }, { "semtex_mp", 40 } };
    static const NamePick camperEquipment[] = { { "claymore_mp", 65 }, { "c4_mp", 35 } };
    static const NamePick camperPerk1[] = { { "specialty_scavenger", 50 }, { "specialty_fastreload", 50 } };
    static const NamePick camperPerk2[] = { { "specialty_coldblooded", 45 }, { "specialty_hardline", 30 }, { "specialty_flakjacket", 25 } };
    static const NamePick camperPerk3[] = { { "specialty_detectexplosive", 40 }, { "specialty_bulletaccuracy", 30 }, { "specialty_fastadsmove", 30 } };
    static const NamePick camperTacticals[] = { { "concussion_grenade", 40 }, { "flash_grenade", 30 }, { "lidar_grenade", 30 } };

    static const WeaponPick noobPrimaries[] = {
        { "ecr", 20, false, { { "gl", "none", 35 }, { "acog", "none", 25 }, { "none", "none", 40 }, { nullptr, nullptr, 0 } } },
        { "scar", 16, false, { { "gl", "none", 40 }, { "none", "none", 60 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "asmk27", 14, false, { { "none", "none", 60 }, { "acog", "none", 40 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "type104", 14, false, { { "none", "none", 50 }, { "hrof", "none", 50 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "xm108", 12, false, { { "none", "none", 60 }, { "reflex", "none", 40 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "p90", 12, false, { { "none", "none", 50 }, { "hrof", "none", 50 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "cheytac", 12, false, { { "none", "none", 60 }, { "acog", "none", 40 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
    };
    static const WeaponPick noobSecondaries[] = {
        { "beretta", 35, false, { { "none", "none", 70 }, { "akimbo", "none", 30 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "glock", 25, false, { { "none", "none", 70 }, { "akimbo", "none", 30 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "coltanaconda", 20, false, { { "none", "none", 100 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "m320", 20, false, { { "none", "none", 100 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
    };
    static const NamePick noobLethals[] = { { "frag_grenade_mp", 60 }, { "semtex_mp", 25 }, { "throwingknife_mp", 15 } };
    static const NamePick noobEquipment[] = { { "claymore_mp", 70 }, { "c4_mp", 30 } };
    static const NamePick noobPerk1[] = { { "specialty_fastreload", 40 }, { "specialty_scavenger", 30 }, { "specialty_longersprint", 30 } };
    static const NamePick noobPerk2[] = { { "specialty_hardline", 40 }, { "specialty_quickdraw", 35 }, { "specialty_coldblooded", 25 } };
    static const NamePick noobPerk3[] = { { "specialty_bulletaccuracy", 40 }, { "specialty_quieter", 30 }, { "specialty_fastadsmove", 30 } };
    static const NamePick noobTacticals[] = { { "flash_grenade", 50 }, { "concussion_grenade", 50 } };

    static const WeaponPick tryhardPrimaries[] = {
        { "ump45", 26, false, { { "hrof", "silencer", 40 }, { "fmj", "hrof", 30 }, { "fmj", "silencer", 30 }, { nullptr, nullptr, 0 } } },
        { "p90", 18, false, { { "hrof", "none", 45 }, { "hrof", "silencer", 35 }, { "fmj", "none", 20 }, { nullptr, nullptr, 0 } } },
        { "type104", 16, false, { { "hrof", "reflex", 40 }, { "fmj", "silencer", 35 }, { "silencer", "none", 25 }, { nullptr, nullptr, 0 } } },
        { "ecr", 14, false, { { "match", "silencer", 40 }, { "reflex", "silencer", 30 }, { "fmj", "none", 30 }, { nullptr, nullptr, 0 } } },
        { "scar2", 14, false, { { "match", "reflex", 40 }, { "silencer", "none", 30 }, { "fmj", "none", 30 }, { nullptr, nullptr, 0 } } },
        { "asmk27", 12, false, { { "plusone", "reflex", 40 }, { "hrof", "silencer", 30 }, { "fmj", "none", 30 }, { nullptr, nullptr, 0 } } },
    };
    static const WeaponPick tryhardSecondaries[] = {
        { "spas12", 25, true, { { "grip", "reflex", 50 }, { "grip", "none", 50 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "aa12", 20, true, { { "grip", "xmags", 50 }, { "reflex", "none", 50 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "glock", 25, false, { { "akimbo", "none", 50 }, { "silencer", "none", 50 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
        { "beretta", 30, false, { { "tactical", "none", 70 }, { "none", "none", 30 }, { nullptr, nullptr, 0 }, { nullptr, nullptr, 0 } } },
    };
    static const NamePick tryhardLethals[] = { { "semtex_mp", 45 }, { "throwingknife_mp", 35 }, { "frag_grenade_mp", 20 } };
    static const NamePick tryhardEquipment[] = { { "c4_mp", 60 }, { "claymore_mp", 40 } };
    static const NamePick tryhardPerk1[] = { { "specialty_longersprint", 60 }, { "specialty_fastreload", 40 } };
    static const NamePick tryhardPerk2[] = { { "specialty_quickdraw", 60 }, { "specialty_coldblooded", 40 } };
    static const NamePick tryhardPerk3[] = { { "specialty_quieter", 60 }, { "specialty_fastadsmove", 40 } };
    static const NamePick tryhardTacticals[] = { { "flash_grenade", 55 }, { "concussion_grenade", 45 } };

    const LoadoutPool rusherPool = {
        rusherPrimaries, CountOf(rusherPrimaries), rusherSecondaries, CountOf(rusherSecondaries),
        rusherLethals, CountOf(rusherLethals), rusherEquipment, CountOf(rusherEquipment),
        rusherPerk1, CountOf(rusherPerk1), rusherPerk2, CountOf(rusherPerk2), rusherPerk3, CountOf(rusherPerk3),
        rusherTacticals, CountOf(rusherTacticals), streakSets, CountOf(streakSets),
    };
    const LoadoutPool slayerPool = {
        slayerPrimaries, CountOf(slayerPrimaries), slayerSecondaries, CountOf(slayerSecondaries),
        slayerLethals, CountOf(slayerLethals), slayerEquipment, CountOf(slayerEquipment),
        slayerPerk1, CountOf(slayerPerk1), slayerPerk2, CountOf(slayerPerk2), slayerPerk3, CountOf(slayerPerk3),
        slayerTacticals, CountOf(slayerTacticals), streakSets, CountOf(streakSets),
    };
    const LoadoutPool anchorPool = {
        anchorPrimaries, CountOf(anchorPrimaries), anchorSecondaries, CountOf(anchorSecondaries),
        anchorLethals, CountOf(anchorLethals), anchorEquipment, CountOf(anchorEquipment),
        anchorPerk1, CountOf(anchorPerk1), anchorPerk2, CountOf(anchorPerk2), anchorPerk3, CountOf(anchorPerk3),
        anchorTacticals, CountOf(anchorTacticals), streakSets, CountOf(streakSets),
    };
    const LoadoutPool flankerPool = {
        flankerPrimaries, CountOf(flankerPrimaries), flankerSecondaries, CountOf(flankerSecondaries),
        flankerLethals, CountOf(flankerLethals), flankerEquipment, CountOf(flankerEquipment),
        flankerPerk1, CountOf(flankerPerk1), flankerPerk2, CountOf(flankerPerk2), flankerPerk3, CountOf(flankerPerk3),
        flankerTacticals, CountOf(flankerTacticals), streakSets, CountOf(streakSets),
    };
    const LoadoutPool sniperPool = {
        sniperPrimaries, CountOf(sniperPrimaries), sniperSecondaries, CountOf(sniperSecondaries),
        sniperLethals, CountOf(sniperLethals), sniperEquipment, CountOf(sniperEquipment),
        sniperPerk1, CountOf(sniperPerk1), sniperPerk2, CountOf(sniperPerk2), sniperPerk3, CountOf(sniperPerk3),
        sniperTacticals, CountOf(sniperTacticals), streakSets, CountOf(streakSets),
    };
    const LoadoutPool supportPool = {
        supportPrimaries, CountOf(supportPrimaries), supportSecondaries, CountOf(supportSecondaries),
        supportLethals, CountOf(supportLethals), supportEquipment, CountOf(supportEquipment),
        supportPerk1, CountOf(supportPerk1), supportPerk2, CountOf(supportPerk2), supportPerk3, CountOf(supportPerk3),
        supportTacticals, CountOf(supportTacticals), supportStreakSets, CountOf(supportStreakSets),
    };
    const LoadoutPool sniperLobbyPool = {
        sniperLobbyPrimaries, CountOf(sniperLobbyPrimaries), sniperLobbySecondaries, CountOf(sniperLobbySecondaries),
        sniperLobbyLethals, CountOf(sniperLobbyLethals), sniperLobbyEquipment, CountOf(sniperLobbyEquipment),
        sniperLobbyPerk1, CountOf(sniperLobbyPerk1), sniperLobbyPerk2, CountOf(sniperLobbyPerk2), sniperLobbyPerk3, CountOf(sniperLobbyPerk3),
        sniperLobbyTacticals, CountOf(sniperLobbyTacticals), streakSets, CountOf(streakSets),
    };
    const LoadoutPool tuberPool = {
        tuberPrimaries, CountOf(tuberPrimaries), tuberSecondaries, CountOf(tuberSecondaries),
        tuberLethals, CountOf(tuberLethals), tuberEquipment, CountOf(tuberEquipment),
        tuberPerk1, CountOf(tuberPerk1), tuberPerk2, CountOf(tuberPerk2), tuberPerk3, CountOf(tuberPerk3),
        tuberTacticals, CountOf(tuberTacticals), streakSets, CountOf(streakSets),
    };
    const LoadoutPool kniferPool = {
        kniferPrimaries, CountOf(kniferPrimaries), kniferSecondaries, CountOf(kniferSecondaries),
        kniferLethals, CountOf(kniferLethals), kniferEquipment, CountOf(kniferEquipment),
        kniferPerk1, CountOf(kniferPerk1), kniferPerk2, CountOf(kniferPerk2), kniferPerk3, CountOf(kniferPerk3),
        kniferTacticals, CountOf(kniferTacticals), streakSets, CountOf(streakSets),
    };
    const LoadoutPool shotgunnerPool = {
        shotgunnerPrimaries, CountOf(shotgunnerPrimaries), shotgunnerSecondaries, CountOf(shotgunnerSecondaries),
        shotgunnerLethals, CountOf(shotgunnerLethals), shotgunnerEquipment, CountOf(shotgunnerEquipment),
        shotgunnerPerk1, CountOf(shotgunnerPerk1), shotgunnerPerk2, CountOf(shotgunnerPerk2), shotgunnerPerk3, CountOf(shotgunnerPerk3),
        shotgunnerTacticals, CountOf(shotgunnerTacticals), streakSets, CountOf(streakSets),
    };
    const LoadoutPool camperPool = {
        camperPrimaries, CountOf(camperPrimaries), camperSecondaries, CountOf(camperSecondaries),
        camperLethals, CountOf(camperLethals), camperEquipment, CountOf(camperEquipment),
        camperPerk1, CountOf(camperPerk1), camperPerk2, CountOf(camperPerk2), camperPerk3, CountOf(camperPerk3),
        camperTacticals, CountOf(camperTacticals), streakSets, CountOf(streakSets),
    };
    const LoadoutPool noobPool = {
        noobPrimaries, CountOf(noobPrimaries), noobSecondaries, CountOf(noobSecondaries),
        noobLethals, CountOf(noobLethals), noobEquipment, CountOf(noobEquipment),
        noobPerk1, CountOf(noobPerk1), noobPerk2, CountOf(noobPerk2), noobPerk3, CountOf(noobPerk3),
        noobTacticals, CountOf(noobTacticals), streakSets, CountOf(streakSets),
    };
    const LoadoutPool tryhardPool = {
        tryhardPrimaries, CountOf(tryhardPrimaries), tryhardSecondaries, CountOf(tryhardSecondaries),
        tryhardLethals, CountOf(tryhardLethals), tryhardEquipment, CountOf(tryhardEquipment),
        tryhardPerk1, CountOf(tryhardPerk1), tryhardPerk2, CountOf(tryhardPerk2), tryhardPerk3, CountOf(tryhardPerk3),
        tryhardTacticals, CountOf(tryhardTacticals), streakSets, CountOf(streakSets),
    };

    const NamePick deathstreakPicks[] = { { "specialty_revenge", 30 }, { "specialty_copycat", 30 }, { "specialty_grenadepulldeath", 15 }, { "specialty_juiced", 15 }, { "specialty_combathigh", 10 } };
    const int deathstreakPickCount = CountOf(deathstreakPicks);

    const char* const emptyPerk = "specialty_null";
    const char* const twoPrimariesPerk = "specialty_twoprimaries";

    const StreakCost streakCosts[] = { { "none", 0 } };
    const int streakCostCount = CountOf(streakCosts);
}
