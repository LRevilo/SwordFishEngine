#pragma once
#include <cstdint>
#include <algorithm>

// ---------------------------------------------------------------------------
// BlendMode — 2 bits in MaterialHeader, determines blend pipeline state
// ---------------------------------------------------------------------------
enum class BlendMode : uint32_t
{
    Opaque      = 0,
    Masked      = 1,
    Translucent = 2,
    Additive    = 3,
};

// ---------------------------------------------------------------------------
// MaterialHeader — CPU only, never copied to GPU buffer
// Used on the CPU to determine pipeline ID
// ---------------------------------------------------------------------------
// Bit layout:
//
//  [31:24]  Always 0      — top byte unused, vertex type slotted in here when forming PipelineID
//  [23:8]   Flags         — 16 bits, pipeline state flags, grow upward from bit 8
//             [9:8]   BlendMode   2 bits
//             [10]    DoubleSided 1 bit
//             [11:23] Reserved    — future flags
//  [7:0]    MaterialType  — 8 bits, 256 possible types, stable IDs, never reorder
// ---------------------------------------------------------------------------
struct MaterialHeader
{
    uint32_t Data = 0;

    static constexpr uint32_t MATERIAL_TYPE_MASK  = 0x000000FF; // bits 0-7
    static constexpr uint32_t BLEND_MODE_MASK     = 0x3 << 8;   // bits 8-9
    static constexpr uint32_t DOUBLE_SIDED_BIT    = 1 << 10;    // bit 10
    // bits 11-23 reserved for future flags — grow upward from bit 11
    // bits 24-31 always 0 — vertex type inserted here when forming PipelineID

    static constexpr uint32_t MATERIAL_TYPE_SHIFT = 0;
    static constexpr uint32_t BLEND_MODE_SHIFT    = 8;

    uint32_t  GetMaterialType() const { return Data & MATERIAL_TYPE_MASK; }

    BlendMode GetBlendMode() const { return (BlendMode)((Data & BLEND_MODE_MASK) >> BLEND_MODE_SHIFT); }
    void      SetBlendMode(BlendMode b) { Data = (Data & ~BLEND_MODE_MASK) | (((uint32_t)b & 0x3) << BLEND_MODE_SHIFT);}

    bool IsDoubleSided() const { return Data & DOUBLE_SIDED_BIT; }
    void SetDoubleSided(bool v) { v ? Data |= DOUBLE_SIDED_BIT : Data &= ~DOUBLE_SIDED_BIT; }  

    private:
    // Only MaterialVariant can set the type — it's an immutable tag set at construction
    void SetMaterialType(uint32_t t) { Data = (Data & ~MATERIAL_TYPE_MASK) | (t & MATERIAL_TYPE_MASK); }

    template<typename... Entries>
    friend struct MaterialVariant;
};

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
    static constexpr size_t SIZE      = std::max({sizeof(typename Entries::Type)...});

    // Same idea but for alignment — picks the strictest alignment requirement across all types
    static constexpr size_t ALIGNMENT = std::max({alignof(typename Entries::Type)..., alignof(MaterialHeader)});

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

    // Header — CPU only, never copied to GPU buffer
    // Contains material type + render flags — everything needed to determine pipeline ID
    // Top byte always 0 — vertex type inserted here when forming PipelineID
    MaterialHeader                 Header;

    // alignas(ALIGNMENT) ensures the raw byte array starts at the correct memory alignment for whichever type is stored.
    // Without this, reinterpret_cast could give you misaligned access which is undefined behavior.
    // uint8_t Data[SIZE] - just raw bytes, large enough for any type in Entries...
    alignas(ALIGNMENT) uint8_t     Data[SIZE];

    MaterialVariant() : Header{}, Data{} {}    
    
    // TypeOf<T>() - resolves the stable enum value at compile time, stores it in the header at runtime
    // new (Data) T(val) — placement new. Doesn't allocate memory — constructs a T at the address Data.
    // This is how you put a typed object into raw bytes.
    template<typename T>
    void Set(const T& val)
    {
        Header.SetMaterialType((uint32_t)TypeOf<T>());
        new (Data) T(val);
    }
    template<typename T>
    MaterialVariant(const T& val)
    {
        Header.SetMaterialType((uint32_t)TypeOf<T>());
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
        if (Header.GetMaterialType() == (uint32_t)TypeOf<T>()) return reinterpret_cast<T*>(Data);
        return nullptr;
    }

    template<typename T>
    const T* GetIf() const
    {
        if (Header.GetMaterialType() == (uint32_t)TypeOf<T>()) return reinterpret_cast<const T*>(Data);
        return nullptr;
    } 

    template<typename T>
    bool HoldsAlternative() const
    {
        return Header.GetMaterialType() == (uint32_t)TypeOf<T>();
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
        return (EnumType)Header.GetMaterialType();
    }

    bool HasType() const { return Header.GetMaterialType() != 0xFF; }

private:




    // This recursively checks each entry at compile time, but dispatches at runtime:
    // Check if the stored type matches First::EnumValue - if so, call fn with the correctly typed reference
    // if constexpr (sizeof...(Rest) > 0) - if there are more entries to check, recurse with Rest...
    // The final return fn(Get<First::Type>()) is the unreachable fallback that satisfies the compiler's return type deduction
    // In practice you never reach it if Header.GetMaterialType() is valid
    template<typename Fn, typename First, typename... Rest>
    decltype(auto) VisitImpl(Fn&& fn)
    {
        if (Header.GetMaterialType() == (uint32_t)First::EnumValue)
            return fn(Get<typename First::Type>());
        if constexpr (sizeof...(Rest) > 0)
            return VisitImpl<Fn, Rest...>(std::forward<Fn>(fn));
        return fn(Get<typename First::Type>());
    }

    template<typename Fn, typename First, typename... Rest>
    decltype(auto) VisitImpl(Fn&& fn) const
    {
        if (Header.GetMaterialType() == (uint32_t)First::EnumValue)
            return fn(Get<typename First::Type>());
        if constexpr (sizeof...(Rest) > 0)
            return VisitImpl<Fn, Rest...>(std::forward<Fn>(fn));
        return fn(Get<typename First::Type>());
    }
};