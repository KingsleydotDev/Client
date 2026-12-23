#include "component/botlib/bind.hpp"
#include "component/botlib/console.hpp"

#include <Windows.h>

namespace jb
{
    static constexpr std::uintptr_t idaImageBase = 0x10000000;

    std::uintptr_t Resolve(std::uintptr_t idaAddress)
    {
        static const std::uintptr_t module = reinterpret_cast<std::uintptr_t>(GetModuleHandleA("jb_mp_s.dll"));
        if (idaAddress < idaImageBase || !module)
        {
            console::Print("bots: unresolved binding %08X", static_cast<unsigned>(idaAddress));
            __debugbreak();
        }
        return idaAddress - idaImageBase + module;
    }
}
