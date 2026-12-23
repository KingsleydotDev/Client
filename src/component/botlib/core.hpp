#pragma once

#include "component/botlib/bind.hpp"

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstring>

namespace jb
{
    struct gclient_s;
    struct gentity_s;
    struct playerState_s;
    struct TurretInfo;

    enum CmdButton : int
    {
        cmdButtonAttack = 0x1,
        cmdButtonSprint = 0x2,
        cmdButtonMelee = 0x4,
        cmdButtonUse = 0x8,
        cmdButtonReload = 0x10,
        cmdButtonUseReload = 0x20,
        cmdButtonProne = 0x100,
        cmdButtonCrouch = 0x200,
        cmdButtonUp = 0x400,
        cmdButtonAds = 0x800,
        cmdButtonFrag = 0x4000,
        cmdButtonSpecial = 0x8000,
        cmdButtonSelectLocation = 0x10000,
        cmdButtonBreath = 0x2000,
    };

    enum ConnState : int
    {
        connStateActive = 4,
    };

    constexpr int clientLimit = 62;

    struct Bounds
    {
        float midPoint[3];
        float halfSize[3];
    };
    static_assert(sizeof(Bounds) == 24);

    struct usercmd_s
    {
        int serverTime;
        int buttons;
        unsigned short weapon;
        unsigned char playerStateByte;
        unsigned char pad0;
        unsigned short offHandIndex;
        unsigned short pad1;
        int angles[3];
        signed char forwardmove;
        char pad2;
        signed char rightmove;
        unsigned char loadoutClass;
        char pad3[4];
        float meleeChargeYaw;
        unsigned char meleeChargeDist;
        char pad4[3];
    };
    static_assert(offsetof(usercmd_s, weapon) == 0x8);
    static_assert(offsetof(usercmd_s, offHandIndex) == 0xC);
    static_assert(offsetof(usercmd_s, angles) == 0x10);
    static_assert(offsetof(usercmd_s, forwardmove) == 0x1C);
    static_assert(offsetof(usercmd_s, rightmove) == 0x1E);
    static_assert(offsetof(usercmd_s, loadoutClass) == 0x1F);
    static_assert(offsetof(usercmd_s, meleeChargeYaw) == 0x24);
    static_assert(offsetof(usercmd_s, meleeChargeDist) == 0x28);
    static_assert(sizeof(usercmd_s) == 0x2C);

    struct netadr_t
    {
        int type;
    };

    struct netchan_t
    {
        int outgoingSequence;
        char pad0[12];
        netadr_t remoteAddress;
    };

    struct client_t
    {
        int state;
        int pad0;
        int deltaMessage;
        int pad1;
        netchan_t netchan;
        char pad2[0x620];
        char userinfo[0x400];
        char pad3[0x20848];
        gentity_s* gentity;
        char name[32];
        char pad4[0x6483C];
        int ping;
        char pad5[0x2080C];
        int guid;
        unsigned short scriptId;
        unsigned short pad6;
        int bIsTestClient;
        char pad7[0x200C];
    };
    static_assert(offsetof(client_t, netchan.outgoingSequence) == 0x10);
    static_assert(offsetof(client_t, netchan.remoteAddress.type) == 0x20);
    static_assert(offsetof(client_t, userinfo) == 0x644);
    static_assert(offsetof(client_t, gentity) == 0x2128C);
    static_assert(offsetof(client_t, name) == 0x21290);
    static_assert(offsetof(client_t, ping) == 0x85AEC);
    static_assert(offsetof(client_t, guid) == 0xA62FC);
    static_assert(offsetof(client_t, bIsTestClient) == 0xA6304);
    static_assert(sizeof(client_t) == 0xA8314);

    union DvarValue
    {
        bool enabled;
        int integer;
        unsigned int unsignedInt;
        float value;
        float vector[4];
        const char* string;
        unsigned char color[4];
    };

    struct dvar_t
    {
        const char* name;
        const char* description;
        unsigned short flags;
        unsigned short pad0;
        unsigned char type;
        bool modified;
        unsigned char pad1[2];
        DvarValue current;
        DvarValue latched;
        DvarValue reset;
    };
    static_assert(offsetof(dvar_t, type) == 12);
    static_assert(offsetof(dvar_t, current) == 16);
    static_assert(offsetof(dvar_t, latched) == 32);
    static_assert(offsetof(dvar_t, reset) == 48);

    inline constexpr Ref<client_t*> svs_clients{ 0x11CA5D8C };
    inline constexpr Ref<int> svs_time{ 0x11CA5D84 };
    inline constexpr Ref<dvar_t*> sv_maxclients{ 0x112EBEFC };
    inline constexpr Ref<dvar_t*> sv_privateClients{ 0x112EBEF8 };
    inline constexpr Ref<dvar_t*> sv_mapname{ 0x1130BF28 };
    inline constexpr Ref<dvar_t*> g_gametype{ 0x1130BF24 };
    inline constexpr Ref<dvar_t*> com_sv_running{ 0x10711ABC };
    inline constexpr Ref<int> svState{ 0x112828F0 };

    struct NumClients
    {
        operator int() const
        {
            const dvar_t* const dvar = sv_maxclients;
            const int count = dvar ? dvar->current.integer : 0;
            return count > clientLimit + 1 ? clientLimit + 1 : count;
        }
    };
    inline constexpr NumClients svs_numClients{};

    struct Host
    {
        dvar_t* (*findDvar)(const char* name);
        void (*setDvarFromString)(const char* name, const char* value);
        dvar_t* (*registerInt)(const char* name, int value, int minValue, int maxValue, const char* description);
        void (*addCommand)(const char* name, void (*callback)());
        int (*commandArgCount)();
        const char* (*commandArg)(int index);
        void (*addText)(const char* text);
        void (*print)(const char* text);
    };
    extern Host host;

    inline dvar_t* Dvar_FindVar(const char* name) { return host.findDvar(name); }
    inline void Dvar_SetFromStringByName(const char* name, const char* value) { host.setDvarFromString(name, value); }
    inline dvar_t* Dvar_RegisterInt(const char* name, int value, int minValue, int maxValue, int, const char* description)
    {
        return host.registerInt(name, value, minValue, maxValue, description);
    }
    inline void Cbuf_AddText(int, const char* text) { host.addText(text); }

    int Sys_Milliseconds();

    void SV_ClientThink(client_t* client, usercmd_s* userCmd);
    void SV_DropClientFn(client_t* client, const char* reason, bool tellThem);

    gentity_s* AddNamedTestClient(const char* name);

    bool ReenterTestClient(client_t* client);

    inline bool TrySetDvarString(const char* name, const char* value)
    {
        if (!Dvar_FindVar(name))
        {
            return false;
        }

        Dvar_SetFromStringByName(name, value);

        return true;
    }

    inline bool TrySetDvarInt(const char* name, int value)
    {
        char text[16];
        std::snprintf(text, sizeof(text), "%d", value);

        return TrySetDvarString(name, text);
    }

    inline bool TryReadDvarInt(const char* name, int& out)
    {
        const dvar_t* const dvar = Dvar_FindVar(name);
        if (!dvar)
        {
            return false;
        }

        out = dvar->current.integer;

        return true;
    }
}
