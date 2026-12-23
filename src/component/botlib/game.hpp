#pragma once

#include "component/botlib/player.hpp"

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstring>

namespace jb
{

    enum EntityType : int
    {
        entityTypeGeneral = 0,
        entityTypePlayer = 1,
        entityTypePlayerCorpse = 3,
        entityTypeItem = 4,
        entityTypeMissile = 5,
        entityTypeScriptMover = 7,
        entityTypeTurret = 12,
        entityTypeHelicopter = 13,
        entityTypePlane = 14,
        entityTypeVehicle = 15,
        entityTypeTrigger = 20,
    };

    enum ObjectiveStateNum : int
    {
        objectiveStateActive = 1,
        objectiveStateCurrent = 4,
    };

    enum SessionState : int
    {
        sessionStatePlaying = 0,
        sessionStateDead = 1,
        sessionStateSpectator = 2,
        sessionStateIntermission = 3,
    };

    enum Configstring : int
    {
        csModels = 677,
        csModelCount = 256,
        csScriptMenus = 1581,
        csMaterials = 1613,
        csMaterialCount = 128,
        csCount = 2048,
    };

    constexpr int entityNumNone = 1023;

    constexpr int entityNumWorld = 1022;

    constexpr int gentityMaxEntities = 1024;

    constexpr int levelObjectiveCount = 16;

    struct clientState_s
    {
        int clientIndex;
        int team;
        int modelindex;
        char pad0[0x60];
        char name[32];
        char pad1[4];
        int rankIcon;
        char pad2[0x1C];
    };
    static_assert(offsetof(clientState_s, team) == 0x4);
    static_assert(offsetof(clientState_s, modelindex) == 0x8);
    static_assert(offsetof(clientState_s, name) == 0x6C);
    static_assert(offsetof(clientState_s, rankIcon) == 0x90);
    static_assert(sizeof(clientState_s) == 0xB0);

    struct clientSession_t
    {
        int sessionState;
        int forceSpectatorClient;
        int status_icon;
        int archiveTime;
        int score;
        int deaths;
        int kills;
        int assists;
        unsigned short scriptPersId;
        unsigned short pad0;
        int connected;
        char pad1[0x80];
        int maxHealth;
        char pad2[0x20];
        clientState_s cs;
        int psOffsetTime;
    };

    struct gclient_s
    {
        playerState_s ps;
        clientSession_t sess;
        int spectatorClient;
        char pad0[8];
        int frozen;
        int pad1;
        int buttons;
        char pad2[0x10C];
    };
    static_assert(sizeof(playerState_s) == 0x321C);
    static_assert(offsetof(gclient_s, sess.sessionState) == 0x321C);
    static_assert(offsetof(gclient_s, sess.forceSpectatorClient) == 0x3220);
    static_assert(offsetof(gclient_s, sess.score) == 0x322C);
    static_assert(offsetof(gclient_s, sess.deaths) == 0x3230);
    static_assert(offsetof(gclient_s, sess.kills) == 0x3234);
    static_assert(offsetof(gclient_s, sess.assists) == 0x3238);
    static_assert(offsetof(gclient_s, sess.scriptPersId) == 0x323C);
    static_assert(offsetof(gclient_s, sess.connected) == 0x3240);
    static_assert(offsetof(gclient_s, sess.maxHealth) == 0x32C4);
    static_assert(offsetof(gclient_s, sess.cs.team) == 0x32EC);
    static_assert(offsetof(gclient_s, sess.cs.name) == 0x3354);
    static_assert(offsetof(gclient_s, sess.cs.rankIcon) == 0x3378);
    static_assert(offsetof(gclient_s, sess.psOffsetTime) == 0x3398);
    static_assert(offsetof(gclient_s, spectatorClient) == 0x339C);
    static_assert(offsetof(gclient_s, frozen) == 0x33A8);
    static_assert(offsetof(gclient_s, buttons) == 0x33B0);
    static_assert(sizeof(gclient_s) == 0x34C0);

    struct LerpEntityStateMissile
    {
        int launchTime;
        int fuseTime;
        int blinkStart;
        int blinkRate;
        int pinTime;
    };

    struct LerpEntityStateVehicle
    {
        char pad0[0x18];
        int team;
    };

    union LerpEntityStateTypeUnion
    {
        LerpEntityStateMissile missile;
        LerpEntityStateVehicle vehicle;
        char pad[0x2C];
    };

    struct trajectory_t
    {
        int trType;
        int trTime;
        int trDuration;
        float trBase[3];
        float trDelta[3];
    };

    struct LerpEntityState
    {
        int eFlags;
        trajectory_t pos;
        trajectory_t apos;
        LerpEntityStateTypeUnion u;
        int useCount;
    };

    struct entityState_s
    {
        int number;
        int eType;
        LerpEntityState lerp;
        int time2;
        int otherEntityNum;
        int attackerEntityNum;
        int groundEntityNum;
        int loopSound;
        int surfType;
        int index;
        int clientNum;
        int iHeadIcon;
        int iHeadIconTeam;
        int solid;
        int eventParm;
        int eventSequence;
        int events[4];
        int eventParms[4];
        int weapon;
        char pad0[0x20];
        int partBits[6];
        unsigned short target;
        unsigned short pad1;
        unsigned short targetName;
        unsigned short pad2;
    };
    static_assert(offsetof(entityState_s, eType) == 0x4);
    static_assert(offsetof(entityState_s, lerp.eFlags) == 0x8);
    static_assert(offsetof(entityState_s, lerp.pos.trBase) == 0x18);
    static_assert(offsetof(entityState_s, lerp.pos.trDelta) == 0x24);
    static_assert(offsetof(entityState_s, lerp.apos.trBase) == 0x3C);
    static_assert(offsetof(entityState_s, lerp.u.missile.launchTime) == 0x54);
    static_assert(offsetof(entityState_s, lerp.u.missile.fuseTime) == 0x58);
    static_assert(offsetof(entityState_s, lerp.u.vehicle.team) == 0x6C);
    static_assert(offsetof(entityState_s, lerp.useCount) == 0x80);
    static_assert(offsetof(entityState_s, time2) == 0x84);
    static_assert(offsetof(entityState_s, otherEntityNum) == 0x88);
    static_assert(offsetof(entityState_s, attackerEntityNum) == 0x8C);
    static_assert(offsetof(entityState_s, groundEntityNum) == 0x90);
    static_assert(offsetof(entityState_s, surfType) == 0x98);
    static_assert(offsetof(entityState_s, index) == 0x9C);
    static_assert(offsetof(entityState_s, clientNum) == 0xA0);
    static_assert(offsetof(entityState_s, solid) == 0xAC);
    static_assert(offsetof(entityState_s, events) == 0xB8);
    static_assert(offsetof(entityState_s, weapon) == 0xD8);
    static_assert(offsetof(entityState_s, partBits) == 0xFC);
    static_assert(offsetof(entityState_s, target) == 0x114);
    static_assert(offsetof(entityState_s, targetName) == 0x118);
    static_assert(sizeof(entityState_s) == 0x11C);

    inline Bounds BoundsFromMinsMaxs(const float* mins, const float* maxs)
    {
        Bounds out;
        for (int axis = 0; axis < 3; ++axis)
        {
            out.midPoint[axis] = (mins[axis] + maxs[axis]) * 0.5f;
            out.halfSize[axis] = (maxs[axis] - mins[axis]) * 0.5f;
        }
        return out;
    }

    struct entityShared_t
    {
        unsigned char isLinked;
        unsigned char bmodel;
        unsigned char svFlags;
        unsigned char pad0;
        char pad1[8];
        unsigned char isInUse;
        char pad2[7];
        float mins[3];
        float maxs[3];
        int contents;
        float absmin[3];
        float absmax[3];
        float currentOrigin[3];
        float currentAngles[3];
        int ownerNum;
        int pad3;

        Bounds Box() const { return BoundsFromMinsMaxs(mins, maxs); }
        Bounds AbsBox() const { return BoundsFromMinsMaxs(absmin, absmax); }
    };
    static_assert(sizeof(entityShared_t) == 0x68);

    struct gentity_s
    {
        entityState_s s;
        entityShared_t r;
        gclient_s* client;
        TurretInfo* pTurretInfo;
        void* pad0;
        void* vehicle;
        unsigned char physicsObject;
        unsigned char takedamage;
        unsigned char active;
        unsigned char pad1;
        unsigned char model;
        unsigned char handler;
        unsigned char team;
        unsigned char pad2;
        unsigned short classname;
        unsigned short target;
        unsigned short targetname;
        unsigned short pad3;
        int pad4;
        int spawnflags;
        int flags;
        char pad5[0x18];
        int nextthink;
        int health;
        int maxHealth;
        int damage;
        int count;
        char pad6[0x1C];
        int missileTeam;
        char pad7[0x44];
        void* tagInfo;
        gentity_s* tagChildren;
        char pad8[0x48];
    };
    static_assert(offsetof(gentity_s, r.isLinked) == 0x11C);
    static_assert(offsetof(gentity_s, r.bmodel) == 0x11D);
    static_assert(offsetof(gentity_s, r.svFlags) == 0x11E);
    static_assert(offsetof(gentity_s, r.isInUse) == 0x128);
    static_assert(offsetof(gentity_s, r.mins) == 0x130);
    static_assert(offsetof(gentity_s, r.maxs) == 0x13C);
    static_assert(offsetof(gentity_s, r.contents) == 0x148);
    static_assert(offsetof(gentity_s, r.absmin) == 0x14C);
    static_assert(offsetof(gentity_s, r.absmax) == 0x158);
    static_assert(offsetof(gentity_s, r.currentOrigin) == 0x164);
    static_assert(offsetof(gentity_s, r.currentAngles) == 0x170);
    static_assert(offsetof(gentity_s, r.ownerNum) == 0x17C);
    static_assert(offsetof(gentity_s, client) == 0x184);
    static_assert(offsetof(gentity_s, pTurretInfo) == 0x188);
    static_assert(offsetof(gentity_s, vehicle) == 0x190);
    static_assert(offsetof(gentity_s, takedamage) == 0x195);
    static_assert(offsetof(gentity_s, active) == 0x196);
    static_assert(offsetof(gentity_s, model) == 0x198);
    static_assert(offsetof(gentity_s, team) == 0x19A);
    static_assert(offsetof(gentity_s, classname) == 0x19C);
    static_assert(offsetof(gentity_s, target) == 0x19E);
    static_assert(offsetof(gentity_s, targetname) == 0x1A0);
    static_assert(offsetof(gentity_s, spawnflags) == 0x1A8);
    static_assert(offsetof(gentity_s, flags) == 0x1AC);
    static_assert(offsetof(gentity_s, nextthink) == 0x1C8);
    static_assert(offsetof(gentity_s, health) == 0x1CC);
    static_assert(offsetof(gentity_s, damage) == 0x1D4);
    static_assert(offsetof(gentity_s, count) == 0x1D8);
    static_assert(offsetof(gentity_s, missileTeam) == 0x1F8);
    static_assert(offsetof(gentity_s, tagInfo) == 0x240);
    static_assert(offsetof(gentity_s, tagChildren) == 0x244);
    static_assert(sizeof(gentity_s) == 0x290);

    struct objective_t
    {
        int state;
        float origin[3];
        int entNum;
        int teamNum;
        int icon;
    };
    static_assert(offsetof(objective_t, entNum) == 0x10);
    static_assert(offsetof(objective_t, teamNum) == 0x14);
    static_assert(offsetof(objective_t, icon) == 0x18);
    static_assert(sizeof(objective_t) == 28);

    inline constexpr Arr<gentity_s> g_entities{ 0x11961F80 };

    inline constexpr Ref<unsigned short> scr_const_menuresponse{ 0x11961F26 };

    inline constexpr Arr<objective_t> level_objectives{ 0x11A3447C };

    inline constexpr Arr<bool> level_teamHasRadar{ 0x11A3466C };

    inline constexpr Arr<float> cg_refdefViewOrigin{ 0x12A502E8 };

    constexpr std::uintptr_t G_RunFrame = 0x101AC360;
    constexpr std::uintptr_t player_die = 0x10170730;

    using G_RunFrame_t = void (__cdecl*)(int levelTime);

    using player_die_t = int (__cdecl*)(gentity_s* self, gentity_s* inflictor, gentity_s* attacker, int damage,
                                        int unknown, int meansOfDeath, int weapon, const float* direction,
                                        int hitLocation, int timeOffset);

    inline constexpr Ref<const char*> scrMemTreePub{ 0x116357CC };
    inline constexpr Arr<unsigned short> sv_configstrings{ 0x11282D0A };

    inline const char* SL_ConvertToString(unsigned int id)
    {
        if (id == 0)
        {
            return nullptr;
        }
        const char* const base = scrMemTreePub;
        return base + 12 * id + 4;
    }

    inline unsigned int SV_GetConfigstringConst(int index)
    {
        if (index < 0 || index >= csCount)
        {
            return 0;
        }
        return sv_configstrings.get()[index];
    }

    inline void Scr_AddString(const char* value)
    {
        const std::uintptr_t target = Resolve(0x10235DC0);
        __asm
        {
            push esi
            mov esi, value
            call target
            pop esi
        }
    }

    using Scr_NotifyEntity_t = void (__cdecl*)(int entityNum, int classNum, unsigned int stringId, unsigned int paramCount);
    inline constexpr Fn<Scr_NotifyEntity_t> Scr_NotifyEntity{ 0x10237720 };

    inline void Scr_Notify(gentity_s* entity, unsigned short stringId, unsigned int paramCount)
    {
        Scr_NotifyEntity(entity->s.number, 0, stringId, paramCount);
    }
}
