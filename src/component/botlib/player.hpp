#pragma once

#include "component/botlib/world.hpp"

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstring>

namespace jb
{
    enum PmFlag : int
    {
        pmFlagProne = 0x1,
        pmFlagDucked = 0x2,
        pmFlagTraverse = 0x8,
        pmFlagSprint = 0x8000,
        pmFlagShellshocked = 0x10000,
    };

    enum TravType : int
    {
        travTypeLadder = 2,
        travTypeMantleFirst = 4,
        travTypeMantleLast = 6,
        travTypePipe = 7,
    };

    constexpr int eFlagUsingTurret = 0x200;

    enum CoverFlag : int
    {
        coverFlagInCover = 0x1,
    };

    enum WeaponStateNum : int
    {
        weaponStateOffhandFirst = 18,
        weaponStateOffhandStart = 21,
    };

    enum WeapClass : int
    {
        weapClassRifle = 0,
        weapClassSniper = 1,
        weapClassMg = 2,
        weapClassSmg = 3,
        weapClassSpread = 4,
        weapClassPistol = 5,
        weapClassGrenade = 6,
        weapClassOther = 7,
    };

    enum QosWeapClass : int
    {
        qosClassUnarmed = 0,
        qosClassRifle = 1,
        qosClassMg = 2,
        qosClassSmg = 3,
        qosClassSpread = 4,
        qosClassPistol = 5,
        qosClassGrenade = 6,
        qosClassRocketLauncher = 7,
        qosClassTurret = 8,
        qosClassNonPlayer = 9,
        qosClassItem = 10,
        qosClassTaser = 11,
        qosClassPhone = 12,
    };

    enum WeapType : int
    {
        weapTypeBullet = 0,
        weapTypeGrenade = 1,
        weapTypeProjectile = 2,
        weapTypeBinoculars = 3,
    };

    enum WeapInventoryType : int
    {
        weapInventoryPrimary = 0,
        weapInventoryOffhand = 1,
        weapInventoryItem = 2,
        weapInventoryAltMode = 3,
        weapInventorySidearm = 4,
        weapInventoryPower = 5,
    };

    enum WeapFireType : int
    {
        weapFireFullAuto = 0,
        weapFireSingle = 1,
        weapFireBurst2 = 2,
        weapFireBurst3 = 3,
        weapFireBurst4 = 4,
    };

    enum PerkBit : unsigned int
    {
        psPerkArmorPiercing = 0x800000,
    };

    constexpr int weaponIndexLimit = 256;

    struct playerState_s
    {
        int commandTime;
        int pm_type;
        int bobCycle;
        int pm_flags;
        int weapFlags;
        int otherFlags;
        int pm_time;
        char pad0[4];
        float origin[3];
        float velocity[3];
        char pad1[8];
        int weaponTime;
        int launchTime;
        int weaponDelay;
        char pad2[8];
        int grenadeTimeLeft;
        int throwbackGrenadeOwner;
        int throwbackGrenadeTimeLeft;
        int weaponRestrictKickTime;
        char pad3[16];
        float delta_angles[3];
        int groundEntityNum;
        char pad4[56];
        int eFlags;
        char pad5[40];
        int clientNum;
        struct
        {
            int offHandIndex;
            int weapon;
            int weaponState;
            int weaponShotCount;
            float fWeaponPosFrac;
        } weapCommon;
        char pad6[12];
        int fireType;
        int viewmodelIndex;
        char pad7[8];
        float viewangles[3];
        int viewHeightTarget;
        float viewHeightCurrent;
        char pad8[32];
        int damageEvent;
        int damageYaw;
        int damagePitch;
        int damageCount;
        char pad9[36];
        int ammo[weaponIndexLimit];
        int ammoclip[weaponIndexLimit];
        char pad10[1024];
        unsigned int weapons[8];
        unsigned int weaponold[8];
        unsigned int weaponrechamber[8];
        char pad11[340];
        int locationSelectionInfo;
        int sprintButtonUpRequired;
        int sprintDelay;
        int lastSprintStart;
        int lastSprintEnd;
        int lastSprintEmpty;
        int sprintStartMaxLength;
        char pad12[32];
        int travType;
        int travState;
        char pad13[48];
        float travYaw;
        char pad14[16];
        int coverFlags;
        char pad15[228];
        int loadoutClass;
        char pad16[4];
        unsigned char playerStateByte;
        char pad17[15];
        unsigned int perks[1];
        char pad18[48];
        float aimSpreadScale;
        int shellshockIndex;
        int shellshockTime;
        int shellshockDuration;
        char pad19[8472];
    };
    static_assert(offsetof(playerState_s, pm_type) == 0x4);
    static_assert(offsetof(playerState_s, pm_flags) == 0xC);
    static_assert(offsetof(playerState_s, origin) == 0x20);
    static_assert(offsetof(playerState_s, velocity) == 0x2C);
    static_assert(offsetof(playerState_s, weaponTime) == 0x40);
    static_assert(offsetof(playerState_s, weaponDelay) == 0x48);
    static_assert(offsetof(playerState_s, grenadeTimeLeft) == 0x54);
    static_assert(offsetof(playerState_s, throwbackGrenadeOwner) == 0x58);
    static_assert(offsetof(playerState_s, weaponRestrictKickTime) == 0x60);
    static_assert(offsetof(playerState_s, delta_angles) == 0x74);
    static_assert(offsetof(playerState_s, groundEntityNum) == 0x80);
    static_assert(offsetof(playerState_s, eFlags) == 0xBC);
    static_assert(offsetof(playerState_s, clientNum) == 0xE8);
    static_assert(offsetof(playerState_s, weapCommon.weapon) == 0xF0);
    static_assert(offsetof(playerState_s, weapCommon.weaponState) == 0xF4);
    static_assert(offsetof(playerState_s, weapCommon.fWeaponPosFrac) == 0xFC);
    static_assert(offsetof(playerState_s, fireType) == 0x10C);
    static_assert(offsetof(playerState_s, viewmodelIndex) == 0x110);
    static_assert(offsetof(playerState_s, viewangles) == 0x11C);
    static_assert(offsetof(playerState_s, viewHeightTarget) == 0x128);
    static_assert(offsetof(playerState_s, viewHeightCurrent) == 0x12C);
    static_assert(offsetof(playerState_s, damageEvent) == 0x150);
    static_assert(offsetof(playerState_s, damageCount) == 0x15C);
    static_assert(offsetof(playerState_s, ammo) == 0x184);
    static_assert(offsetof(playerState_s, ammoclip) == 0x584);
    static_assert(offsetof(playerState_s, weapons) == 0xD84);
    static_assert(offsetof(playerState_s, weaponold) == 0xDA4);
    static_assert(offsetof(playerState_s, weaponrechamber) == 0xDC4);
    static_assert(offsetof(playerState_s, locationSelectionInfo) == 0xF38);
    static_assert(offsetof(playerState_s, sprintStartMaxLength) == 0xF50);
    static_assert(offsetof(playerState_s, travType) == 0xF74);
    static_assert(offsetof(playerState_s, travState) == 0xF78);
    static_assert(offsetof(playerState_s, travYaw) == 0xFAC);
    static_assert(offsetof(playerState_s, coverFlags) == 0xFC0);
    static_assert(offsetof(playerState_s, loadoutClass) == 0x10A8);
    static_assert(offsetof(playerState_s, playerStateByte) == 0x10B0);
    static_assert(offsetof(playerState_s, perks) == 0x10C0);
    static_assert(offsetof(playerState_s, aimSpreadScale) == 0x10F4);
    static_assert(offsetof(playerState_s, shellshockTime) == 0x10FC);
    static_assert(offsetof(playerState_s, shellshockDuration) == 0x1100);
    static_assert(sizeof(playerState_s) == 0x321C);

    struct TurretInfo
    {
        int inuse;
        int flags;
        int fireTime;
        float arcmin[2];
        float arcmax[2];
        float dropPitch;
        char pad0[44];
    };
    static_assert(offsetof(TurretInfo, arcmin) == 0xC);
    static_assert(offsetof(TurretInfo, arcmax) == 0x14);
    static_assert(sizeof(TurretInfo) == 0x4C);

    struct WeaponDef
    {
        const char* szInternalName;
        char pad0[164];
        int weapType;
        int qosWeapClass;
        int penetrateType;
        char pad1[8];
        int inventoryType;
        int fireType;
        char pad2[460];
        int iAmmoIndex;
        char pad3[4];
        int iClipIndex;
        char pad4[4];
        int iClipSize;
        int shotCount;
        char pad5[12];
        int damage;
        char pad6[12];
        int iFireDelay;
        char pad7[12];
        int iFireTime;
        char pad8[8];
        int iRechamberTime;
        char pad9[4];
        int iHoldFireTime;
        char pad10[12];
        int iReloadTime;
        char pad11[8];
        int iReloadEmptyTime;
        int iReloadAddTime;
        char pad12[12];
        int iDropTime;
        int iRaiseTime;
        char pad13[8];
        int quickDropTime;
        int quickRaiseTime;
        char pad14[64];
        int fuseTime;
        char pad15[80];
        const void* overlayMaterial;
        int overlayReticle;
        char pad16[52];
        float hipSpreadStandMin;
        float hipSpreadDuckedMin;
        float hipSpreadCoverMin;
        float hipSpreadStandMax;
        float hipSpreadDuckedMax;
        float hipSpreadCoverMax;
        float hipSpreadDecayRate;
        float hipSpreadFireAdd;
        char pad17[4];
        float hipSpreadTurnAdd;
        char pad18[4];
        float hipSpreadMoveAdd;
        char pad19[4];
        float hipSpreadDuckedDecay;
        char pad20[8];
        int iAdsTransInTime;
        int iAdsTransOutTime;
        char pad21[96];
        int bBoltAction;
        int aimDownSight;
        char pad22[36];
        int bClipOnly;
        char pad23[48];
        int bSegmentedReload;
        char pad24[12];
        int altWeaponIndex;
        char pad25[188];
        int iProjectileSpeed;
        int iProjectileSpeedUp;
        char pad26[380];
        int adsGunKickReducedKickBullets;
        float adsGunKickReducedKickPercent;
        char pad27[32];
        float adsViewKickPitchMin;
        float adsViewKickPitchMax;
        float adsViewKickYawMin;
        float adsViewKickYawMax;
        float fAdsViewKickCenterSpeed;
        char pad28[8];
        float adsSpread;
        char pad29[8];
        int hipGunKickReducedKickBullets;
        float hipGunKickReducedKickPercent;
        char pad30[32];
        float hipViewKickPitchMin;
        float hipViewKickPitchMax;
        float hipViewKickYawMin;
        float hipViewKickYawMax;
        float fHipViewKickCenterSpeed;
        char pad31[204];
        int minDamage;
        char pad32[4];
        float fMaxDamageRange;
        float fMinDamageRange;
        char pad33[12];
        float locationDamageMultipliers[19];
        char pad34[432];
    };
    static_assert(offsetof(WeaponDef, szInternalName) == 0x0);
    static_assert(offsetof(WeaponDef, weapType) == 0xA8);
    static_assert(offsetof(WeaponDef, qosWeapClass) == 0xAC);
    static_assert(offsetof(WeaponDef, penetrateType) == 0xB0);
    static_assert(offsetof(WeaponDef, inventoryType) == 0xBC);
    static_assert(offsetof(WeaponDef, fireType) == 0xC0);
    static_assert(offsetof(WeaponDef, iAmmoIndex) == 0x290);
    static_assert(offsetof(WeaponDef, iClipIndex) == 0x298);
    static_assert(offsetof(WeaponDef, iClipSize) == 0x2A0);
    static_assert(offsetof(WeaponDef, shotCount) == 0x2A4);
    static_assert(offsetof(WeaponDef, damage) == 0x2B4);
    static_assert(offsetof(WeaponDef, iFireDelay) == 0x2C4);
    static_assert(offsetof(WeaponDef, iFireTime) == 0x2D4);
    static_assert(offsetof(WeaponDef, iRechamberTime) == 0x2E0);
    static_assert(offsetof(WeaponDef, iHoldFireTime) == 0x2E8);
    static_assert(offsetof(WeaponDef, iReloadTime) == 0x2F8);
    static_assert(offsetof(WeaponDef, iReloadEmptyTime) == 0x304);
    static_assert(offsetof(WeaponDef, iReloadAddTime) == 0x308);
    static_assert(offsetof(WeaponDef, iDropTime) == 0x318);
    static_assert(offsetof(WeaponDef, iRaiseTime) == 0x31C);
    static_assert(offsetof(WeaponDef, quickDropTime) == 0x328);
    static_assert(offsetof(WeaponDef, quickRaiseTime) == 0x32C);
    static_assert(offsetof(WeaponDef, fuseTime) == 0x370);
    static_assert(offsetof(WeaponDef, overlayMaterial) == 0x3C4);
    static_assert(offsetof(WeaponDef, overlayReticle) == 0x3C8);
    static_assert(offsetof(WeaponDef, hipSpreadStandMin) == 0x400);
    static_assert(offsetof(WeaponDef, hipSpreadDuckedMin) == 0x404);
    static_assert(offsetof(WeaponDef, hipSpreadCoverMin) == 0x408);
    static_assert(offsetof(WeaponDef, hipSpreadStandMax) == 0x40C);
    static_assert(offsetof(WeaponDef, hipSpreadDuckedMax) == 0x410);
    static_assert(offsetof(WeaponDef, hipSpreadCoverMax) == 0x414);
    static_assert(offsetof(WeaponDef, hipSpreadDecayRate) == 0x418);
    static_assert(offsetof(WeaponDef, hipSpreadFireAdd) == 0x41C);
    static_assert(offsetof(WeaponDef, hipSpreadTurnAdd) == 0x424);
    static_assert(offsetof(WeaponDef, hipSpreadMoveAdd) == 0x42C);
    static_assert(offsetof(WeaponDef, hipSpreadDuckedDecay) == 0x434);
    static_assert(offsetof(WeaponDef, iAdsTransInTime) == 0x440);
    static_assert(offsetof(WeaponDef, iAdsTransOutTime) == 0x444);
    static_assert(offsetof(WeaponDef, bBoltAction) == 0x4A8);
    static_assert(offsetof(WeaponDef, aimDownSight) == 0x4AC);
    static_assert(offsetof(WeaponDef, bClipOnly) == 0x4D4);
    static_assert(offsetof(WeaponDef, bSegmentedReload) == 0x508);
    static_assert(offsetof(WeaponDef, altWeaponIndex) == 0x518);
    static_assert(offsetof(WeaponDef, iProjectileSpeed) == 0x5D8);
    static_assert(offsetof(WeaponDef, iProjectileSpeedUp) == 0x5DC);
    static_assert(offsetof(WeaponDef, adsGunKickReducedKickBullets) == 0x75C);
    static_assert(offsetof(WeaponDef, adsGunKickReducedKickPercent) == 0x760);
    static_assert(offsetof(WeaponDef, adsViewKickPitchMin) == 0x784);
    static_assert(offsetof(WeaponDef, adsViewKickPitchMax) == 0x788);
    static_assert(offsetof(WeaponDef, adsViewKickYawMin) == 0x78C);
    static_assert(offsetof(WeaponDef, adsViewKickYawMax) == 0x790);
    static_assert(offsetof(WeaponDef, fAdsViewKickCenterSpeed) == 0x794);
    static_assert(offsetof(WeaponDef, adsSpread) == 0x7A0);
    static_assert(offsetof(WeaponDef, hipGunKickReducedKickBullets) == 0x7AC);
    static_assert(offsetof(WeaponDef, hipGunKickReducedKickPercent) == 0x7B0);
    static_assert(offsetof(WeaponDef, hipViewKickPitchMin) == 0x7D4);
    static_assert(offsetof(WeaponDef, hipViewKickPitchMax) == 0x7D8);
    static_assert(offsetof(WeaponDef, hipViewKickYawMin) == 0x7DC);
    static_assert(offsetof(WeaponDef, hipViewKickYawMax) == 0x7E0);
    static_assert(offsetof(WeaponDef, fHipViewKickCenterSpeed) == 0x7E4);
    static_assert(offsetof(WeaponDef, minDamage) == 0x8B4);
    static_assert(offsetof(WeaponDef, fMaxDamageRange) == 0x8BC);
    static_assert(offsetof(WeaponDef, fMinDamageRange) == 0x8C0);
    static_assert(offsetof(WeaponDef, locationDamageMultipliers) == 0x8D0);
    static_assert(sizeof(WeaponDef) == 0xACC);

    inline constexpr Arr<const WeaponDef*> bg_weaponDefs{ 0x118DA878 };

    inline constexpr Ref<int> bg_lastWeaponIndex{ 0x11A765A4 };

    inline const WeaponDef* BG_GetWeaponDef(int index)
    {
        if (index < 0 || index > bg_lastWeaponIndex || index >= weaponIndexLimit)
        {
            return nullptr;
        }
        return bg_weaponDefs[index];
    }

    inline const char* BG_GetWeaponName(int index)
    {
        const WeaponDef* const weaponDef = BG_GetWeaponDef(index);
        return weaponDef ? weaponDef->szInternalName : nullptr;
    }

    int WeaponClassOf(const WeaponDef* weaponDef);

    inline bool HasWeapon(const playerState_s* playerState, int index)
    {
        return index > 0 && index < weaponIndexLimit
            && (playerState->weapons[index >> 5] & (1u << (index & 31))) != 0;
    }

    template <typename Visitor>
    int VisitHeldWeapons(const playerState_s* playerState, Visitor visit)
    {
        constexpr int order[] = { weapInventoryPrimary, weapInventoryPower, weapInventorySidearm,
                                  weapInventoryOffhand, weapInventoryItem, weapInventoryAltMode };
        for (const int inventory : order)
        {
            for (int index = 1; index < weaponIndexLimit; ++index)
            {
                if (!HasWeapon(playerState, index))
                {
                    continue;
                }
                const WeaponDef* const weaponDef = BG_GetWeaponDef(index);
                if (weaponDef && weaponDef->inventoryType == inventory && visit(index))
                {
                    return index;
                }
            }
        }
        return 0;
    }

    inline playerState_s* SV_GetPlayerstateForClientNum(int clientNum)
    {
        return reinterpret_cast<playerState_s*>(*reinterpret_cast<char**>(Resolve(0x11A34458)) + 0x34C0 * clientNum);
    }
}
