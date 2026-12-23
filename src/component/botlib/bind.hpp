#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>

namespace jb
{
    std::uintptr_t Resolve(std::uintptr_t idaAddress);

    template <typename Signature>
    struct Fn;

    template <typename R, typename... Args>
    struct Fn<R (__cdecl*)(Args...)>
    {
        std::uintptr_t ida;
        R operator()(Args... args) const
        {
            return reinterpret_cast<R (__cdecl*)(Args...)>(Resolve(ida))(args...);
        }
        explicit operator bool() const { return ida != 0; }
    };

    template <typename T>
    struct Ref
    {
        std::uintptr_t ida;
        T& get() const { return *reinterpret_cast<T*>(Resolve(ida)); }
        operator T& () const { return get(); }
        T& operator=(const T& value) const { return get() = value; }
        T* operator&() const { return &get(); }
        template <typename U = T, typename = std::enable_if_t<std::is_pointer_v<U>>>
        U operator->() const { return get(); }
    };

    template <typename T>
    struct Arr
    {
        std::uintptr_t ida;
        T* get() const { return reinterpret_cast<T*>(Resolve(ida)); }
        operator T* () const { return get(); }
    };
}
