#pragma once
#include <cstdint>
#include <algorithm>

namespace SF {


// ---------------------------------------------------------------------------
// MaterialEntry — pairs a material struct type with its stable MaterialType enum value
// Used as template parameters for MaterialVariant
// E.g. MaterialEntry<MaterialPBR, MaterialType::PBR>
// ---------------------------------------------------------------------------
template<typename T, auto E>
struct MaterialEntry
{
    using Type = T;
    static constexpr auto EnumValue = E;
};

// typename... Entries is a parameter pack of MaterialEntry types
// So MaterialVariant<MaterialEntry<MaterialPBR, MaterialType::PBR>, ...>
// means Entries = {MaterialEntry<MaterialPBR, ...>, MaterialEntry<MaterialUnlit, ...>, ...}
template<typename... Entries>
struct MaterialVariant
{
    // sizeof(typename Entries::Type)... expands the pack into {sizeof(MaterialPBR), sizeof(MaterialUnlit), ...}
    // std::max on an initializer list picks the largest
    // constexpr means this is computed at compile time
    // So SIZE is the size of the largest type in the variant, evaluated once, never recomputed
    static constexpr size_t DATA_SIZE = std::max({sizeof(typename Entries::Type)...});

    // Picks the strictest alignment across all material types, minimum 4 bytes
    // Minimum 4 ensures the 4 header bytes are always naturally aligned
    static constexpr size_t MIN_ALIGNMENT = 4;
    static constexpr size_t DATA_ALIGNMENT = std::max({alignof(typename Entries::Type)..., MIN_ALIGNMENT});

    // This recursively walks the entry list at compile time to find the stable enum value for T
    //
    // typename T     - the type we're looking for
    // typename First - the current entry being checked
    // typename... Rest - remaining entries
    //
    // if constexpr - these branches are evaluated at compile time, not runtime. Dead branches are completely eliminated.
    //
    // If T == First::Type - we found it, return First::EnumValue
    // Else if there are more entries - recurse with Rest...
    // Else - T isn't in the list, trigger a compile error via static_assert
    template<typename T, typename First, typename... Rest>
    static constexpr auto TypeOf()
    {
        if constexpr (std::is_same_v<T, typename First::Type>) return First::EnumValue;
        else if constexpr (sizeof...(Rest) > 0) return TypeOf<T, Rest...>();
        else static_assert(sizeof(T) == 0, "Type not registered in MaterialVariant — add a MaterialEntry for it");
    }

    // Convenience wrapper — passes the full Entries list into the recursive TypeOf above
    template<typename T>
    static constexpr auto TypeOf() { return TypeOf<T, Entries...>(); }

    // CPU only — never copied to GPU buffer
    // 4 bytes total, always naturally aligned
    // MaterialType and Flags are the only meaningful fields
    // _pad0 and _pad1 reserved for future use
    uint8_t MaterialType = 0; // stable ID, never reorder — set once at construction, immutable
    uint8_t Flags        = 0; // PipelineFlags — DoubleSided, BlendMode etc
    uint8_t _pad0        = 0;
    uint8_t _pad1        = 0;

    // alignas(ALIGNMENT) ensures the raw byte array starts at the correct memory alignment for whichever type is stored.
    // Without this, reinterpret_cast could give you misaligned access which is undefined behavior.
    // uint8_t Data[SIZE] - just raw bytes, large enough for any type in Entries...
    alignas(DATA_ALIGNMENT) uint8_t Data[DATA_SIZE];

    MaterialVariant() : MaterialType(0), Flags(0), _pad0(0), _pad1(0), Data{} {}

    // TypeOf<T>() - resolves the stable enum value at compile time, stores it in MaterialType at runtime
    // new (Data) T(val) — placement new. Doesn't allocate memory — constructs a T at the address Data.
    // This is how you put a typed object into raw bytes.
    template<typename T>
    void Set(const T& val)
    {
        MaterialType = (uint8_t)TypeOf<T>();
        new (Data) T(val);
    }

    template<typename T>
    MaterialVariant(const T& val) : MaterialType(0), Flags(0), _pad0(0), _pad1(0), Data{}
    {
        MaterialType = (uint8_t)TypeOf<T>();
        new (Data) T(val);
    }

    // reinterpret_cast<T*>(Data) - tells the compiler "treat these bytes as a T*".
    // Then dereference to get a T&. Unchecked - you must know the type is correct.
    template<typename T>
    T& Get() { return *reinterpret_cast<T*>(Data); }

    template<typename T>
    const T& Get() const { return *reinterpret_cast<const T*>(Data); }

    // Runtime check - compares the stored type against T's stable enum value.
    // Returns a pointer if match, nullptr if not. Safe version of Get.
    template<typename T>
    T* GetIf()
    {
        if (MaterialType == (uint8_t)TypeOf<T>()) return reinterpret_cast<T*>(Data);
        return nullptr;
    }

    template<typename T>
    const T* GetIf() const
    {
        if (MaterialType == (uint8_t)TypeOf<T>()) return reinterpret_cast<const T*>(Data);
        return nullptr;
    }

    template<typename T>
    bool HoldsAlternative() const
    {
        return MaterialType == (uint8_t)TypeOf<T>();
    }

    // Fn&& - universal reference, accepts both lvalues and rvalues.
    // std::forward<Fn>(fn) - perfect forwarding, preserves the value category of fn when passing it along.
    // decltype(auto) - deduces the return type from whatever VisitImpl returns, preserving references.
    // VisitImpl<Fn, Entries...> - passes the full entry list into VisitImpl so it can recurse over them.
    template<typename Fn>
    decltype(auto) Visit(Fn&& fn)
    {
        return VisitImpl<Fn, Entries...>(std::forward<Fn>(fn));
    }

    template<typename Fn>
    decltype(auto) Visit(Fn&& fn) const
    {
        return VisitImpl<Fn, Entries...>(std::forward<Fn>(fn));
    }

    // Returns the stable enum value of the active material type
    // Casts to the enum type of the first entry — all entries share the same enum type
    auto Type() const
    {
        using EnumType = decltype(std::tuple_element_t<0, std::tuple<Entries...>>::EnumValue);
        return (EnumType)MaterialType;
    }

    bool HasType() const { return MaterialType != 0xFF; }

private:
    // This recursively checks each entry at compile time, but dispatches at runtime:
    // Check if the stored type matches First::EnumValue - if so, call fn with the correctly typed reference
    // if constexpr (sizeof...(Rest) > 0) - if there are more entries to check, recurse with Rest...
    // The final return fn(Get<First::Type>()) is the unreachable fallback that satisfies the compiler's return type deduction
    // In practice you never reach it if MaterialType is valid
    template<typename Fn, typename First, typename... Rest>
    decltype(auto) VisitImpl(Fn&& fn)
    {
        if (MaterialType == (uint8_t)First::EnumValue)
            return fn(Get<typename First::Type>());
        if constexpr (sizeof...(Rest) > 0)
            return VisitImpl<Fn, Rest...>(std::forward<Fn>(fn));
        return fn(Get<typename First::Type>());
    }

    template<typename Fn, typename First, typename... Rest>
    decltype(auto) VisitImpl(Fn&& fn) const
    {
        if (MaterialType == (uint8_t)First::EnumValue)
            return fn(Get<typename First::Type>());
        if constexpr (sizeof...(Rest) > 0)
            return VisitImpl<Fn, Rest...>(std::forward<Fn>(fn));
        return fn(Get<typename First::Type>());
    }
};   





} // namespace SF
