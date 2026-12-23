#include "component/botlib/control/weapondata.hpp"
#include "component/botlib/player.hpp"
#include <cstring>

namespace jb
{
    int WeaponClassOf(const WeaponDef* weaponDef)
    {
        if (!weaponDef)
        {
            return weapClassOther;
        }
        const char* name = weaponDef->szInternalName;
        if (name && weaponDef->weapType == weapTypeBullet)
        {
            if (std::strncmp(name, "gold_", 5) == 0)
            {
                name += 5;
            }
            for (int i = 0; i < bots::gunClassCount; ++i)
            {
                const size_t length = std::strlen(bots::gunClasses[i].gun);
                if (std::strncmp(name, bots::gunClasses[i].gun, length) == 0 && name[length] == '_')
                {
                    return bots::gunClasses[i].weapClass;
                }
            }
        }
        switch (weaponDef->qosWeapClass)
        {
        case qosClassRifle:
            return weapClassRifle;
        case qosClassMg:
            return weapClassMg;
        case qosClassSmg:
            return weapClassSmg;
        case qosClassSpread:
            return weapClassSpread;
        case qosClassPistol:
            return weapClassPistol;
        case qosClassGrenade:
            return weapClassGrenade;
        default:
            return weapClassOther;
        }
    }
}

namespace jb::bots
{
    static constexpr int hitLocationHead = 2;


    static const WeaponDef* FindWeaponDef(const char* name)
    {
        if (!name)
        {
            return nullptr;
        }
        const int last = bg_lastWeaponIndex;
        for (int index = 1; index <= last; ++index)
        {
            const WeaponDef* weaponDef = BG_GetWeaponDef(index);
            if (weaponDef && weaponDef->szInternalName == name)
            {
                return weaponDef;
            }
        }
        for (int index = 1; index <= last; ++index)
        {
            const WeaponDef* weaponDef = BG_GetWeaponDef(index);
            if (weaponDef && weaponDef->szInternalName && std::strcmp(weaponDef->szInternalName, name) == 0)
            {
                return weaponDef;
            }
        }
        return nullptr;
    }


    static bool IsBulletGun(const WeaponDef* weaponDef)
    {
        if (!weaponDef || weaponDef->weapType != weapTypeBullet)
        {
            return false;
        }
        return weaponDef->qosWeapClass >= qosClassRifle && weaponDef->qosWeapClass <= qosClassPistol;
    }


    bool TryGetGunStats(const char* weaponName, GunStats* out)
    {
        const WeaponDef* def = FindWeaponDef(weaponName);
        if (!IsBulletGun(def))
        {
            return false;
        }

        *out = {};
        out->gun = def->szInternalName;
        switch (def->fireType)
        {
        case weapFireFullAuto:
            out->fireType = FireFullAuto;
            break;
        case weapFireBurst2:
        case weapFireBurst3:
        case weapFireBurst4:
            out->fireType = FireBurst;
            out->burstRounds = def->fireType;
            break;
        default:
            out->fireType = FireSingle;
            break;
        }
        out->clipSize = def->iClipSize;
        out->fireTimeMs = def->iFireTime;
        out->rechamberTimeMs = def->iRechamberTime;
        out->reloadTimeMs = def->iReloadTime;
        out->reloadEmptyTimeMs = def->iReloadEmptyTime;
        out->reloadAddTimeMs = def->iReloadAddTime;
        out->dropTimeMs = def->iDropTime;
        out->raiseTimeMs = def->iRaiseTime;
        out->quickDropTimeMs = def->quickDropTime;
        out->quickRaiseTimeMs = def->quickRaiseTime;
        out->adsInTimeMs = def->iAdsTransInTime;
        out->adsOutTimeMs = def->iAdsTransOutTime;
        out->adsSpread = def->adsSpread;
        out->damage = def->damage;
        out->minDamage = def->minDamage;
        out->maxDamageRange = def->fMaxDamageRange;
        out->minDamageRange = def->fMinDamageRange;
        out->headMulti = def->locationDamageMultipliers[hitLocationHead];
        out->pellets = def->qosWeapClass == qosClassSpread ? def->shotCount : 1;

        out->hip.standMin = def->hipSpreadStandMin;
        out->hip.duckedMin = def->hipSpreadDuckedMin;
        out->hip.proneMin = def->hipSpreadDuckedMin;
        out->hip.standMax = def->hipSpreadStandMax;
        out->hip.duckedMax = def->hipSpreadDuckedMax;
        out->hip.proneMax = def->hipSpreadDuckedMax;
        out->hip.decayRate = def->hipSpreadDecayRate;
        out->hip.fireAdd = def->hipSpreadFireAdd;
        out->hip.turnAdd = def->hipSpreadTurnAdd;
        out->hip.moveAdd = def->hipSpreadMoveAdd;
        out->hip.duckedDecay = def->hipSpreadDuckedDecay;
        out->hip.proneDecay = 1.0f;

        out->adsKick = { def->adsViewKickPitchMin, def->adsViewKickPitchMax, def->adsViewKickYawMin,
                         def->adsViewKickYawMax, def->fAdsViewKickCenterSpeed };
        out->hipKick = { def->hipViewKickPitchMin, def->hipViewKickPitchMax, def->hipViewKickYawMin,
                         def->hipViewKickYawMax, def->fHipViewKickCenterSpeed };
        return true;
    }


    bool TryGetViewKick(const char* weaponName, bool isAds, ViewKick* out)
    {
        GunStats stats = {};
        if (!TryGetGunStats(weaponName, &stats))
        {
            return false;
        }
        if (isAds)
        {
            *out = stats.adsKick;
        }
        else
        {
            *out = stats.hipKick;
        }
        return true;
    }


    bool IsMachinePistol(const char* weaponName)
    {
        const WeaponDef* weaponDef = FindWeaponDef(weaponName);
        return IsBulletGun(weaponDef) && weaponDef->inventoryType == weapInventorySidearm
            && weaponDef->fireType == weapFireFullAuto;
    }
}
