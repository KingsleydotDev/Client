#include "component/botlib/jb.hpp"
#include "component/botlib/console.hpp"

#include <algorithm>
#include <string>

#pragma comment(lib, "winmm.lib")
#include <Windows.h>
#include <mmsystem.h>

namespace jb
{
    Host host = {};

    int Sys_Milliseconds()
    {
        return static_cast<int>(timeGetTime());
    }

    void SV_ClientThink(client_t* client, usercmd_s* userCmd)
    {
        const std::uintptr_t address = Resolve(0x102F0BD0);
        __asm
        {
            pushad
            mov eax, client
            mov edi, userCmd
            call address
            popad
        }
    }

    void SV_DropClientFn(client_t* client, const char* reason, bool tellThem)
    {
        const std::uintptr_t address = Resolve(0x102EFB30);
        const int tell = tellThem ? 1 : 0;
        __asm
        {
            pushad
            push tell
            push reason
            mov ecx, client
            call address
            add esp, 8
            popad
        }
    }

    bool ReenterTestClient(client_t* client)
    {
        int& unsentFragments = *reinterpret_cast<int*>(reinterpret_cast<char*>(client) + 0x3C);
        const bool hadUnsent = unsentFragments != 0;
        unsentFragments = 0;
        reinterpret_cast<int (__cdecl*)(client_t*)>(Resolve(0x102F0580))(client);
        if (client->state != 3)
        {
            return hadUnsent;
        }
        int command[11] = {};
        int* const firstCommand = command;
        const std::uintptr_t address = Resolve(0x102EF480);
        __asm
        {
            pushad
            mov eax, client
            mov edi, firstCommand
            call address
            popad
        }
        return hadUnsent;
    }

    static std::string WithInfoValue(const std::string& info, const std::string& key, const std::string& value)
    {
        std::string out;
        std::size_t pos = 0;
        while (pos < info.size())
        {
            const std::size_t keyStart = info[pos] == '\\' ? pos + 1 : pos;
            const std::size_t keyEnd = info.find('\\', keyStart);
            if (keyEnd == std::string::npos)
            {
                break;
            }
            const std::size_t valueEnd = std::min(info.find('\\', keyEnd + 1), info.size());
            const std::string name = info.substr(keyStart, keyEnd - keyStart);
            if (_stricmp(name.c_str(), key.c_str()) != 0)
            {
                out += '\\' + name + '\\' + info.substr(keyEnd + 1, valueEnd - keyEnd - 1);
            }
            pos = valueEnd;
        }
        return out + '\\' + key + '\\' + value;
    }

    gentity_s* AddNamedTestClient(const char* name)
    {
        int freeSlot = 0;
        while (freeSlot < svs_numClients && svs_clients.get()[freeSlot].state != 0)
        {
            ++freeSlot;
        }
        dvar_t* const privateDvar = sv_privateClients;
        const int savedPrivate = privateDvar ? privateDvar->current.integer : 0;
        if (privateDvar)
        {
            privateDvar->current.integer = freeSlot;
        }
        gentity_s* const entity = reinterpret_cast<gentity_s* (__cdecl*)()>(Resolve(0x102F09A0))();
        if (privateDvar)
        {
            privateDvar->current.integer = savedPrivate;
        }
        if (!entity || !name || !*name)
        {
            return entity;
        }

        const int clientNum = static_cast<int>(entity - g_entities.get());
        if (clientNum < 0 || clientNum >= svs_numClients)
        {
            return entity;
        }

        client_t& client = svs_clients.get()[clientNum];
        std::string info(client.userinfo, strnlen(client.userinfo, sizeof(client.userinfo)));
        info = WithInfoValue(info, "name", name);
        info = WithInfoValue(info, "clanAbbrev", "");
        if (info.size() >= sizeof(client.userinfo))
        {
            return entity;
        }
        std::memset(client.userinfo, 0, sizeof(client.userinfo));
        std::memcpy(client.userinfo, info.data(), info.size());
        std::strncpy(client.name, name, sizeof(client.name) - 1);
        client.name[sizeof(client.name) - 1] = 0;
        reinterpret_cast<void (__cdecl*)(int)>(Resolve(0x104149C0))(clientNum);
        return entity;
    }
}
