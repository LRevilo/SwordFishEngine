// MaterialFlags.h
#pragma once
#include <cstdint>

struct MaterialFlags
{
    uint32_t Value { 0 };

    // Bits 0-7:   AlphaCutoff (0-255)
    // Bits 8-9:   AlphaMode   (0=Opaque, 1=Mask, 2=Blend)
    // Bit  10:    DoubleSided
    // Bit  11:    CastShadows
    // Bit  12:    ReceiveShadows
    // Bits 13-31: reserved

    static constexpr uint32_t MFLAG_DoubleSided    = 1 << 10;
    static constexpr uint32_t MFLAG_CastShadows    = 1 << 11;
    static constexpr uint32_t MFLAG_ReceiveShadows = 1 << 12;

    void SetAlphaCutoff(float cutoff)    { Value = (Value & ~0xFF) | ((uint32_t)(cutoff * 255.0f) & 0xFF); }
    void SetAlphaMode(uint32_t mode)     { Value = (Value & ~(0x3 << 8)) | ((mode & 0x3) << 8); }
    void SetDoubleSided(bool v)          { Value = v ? (Value | MFLAG_DoubleSided)    : (Value & ~MFLAG_DoubleSided); }
    void SetCastShadows(bool v)          { Value = v ? (Value | MFLAG_CastShadows)    : (Value & ~MFLAG_CastShadows); }
    void SetReceiveShadows(bool v)       { Value = v ? (Value | MFLAG_ReceiveShadows) : (Value & ~MFLAG_ReceiveShadows); }

    float    GetAlphaCutoff()    const { return (float)(Value & 0xFF) / 255.0f; }
    uint32_t GetAlphaMode()      const { return (Value >> 8) & 0x3; }
    bool     GetDoubleSided()    const { return (Value & MFLAG_DoubleSided)    != 0; }
    bool     GetCastShadows()    const { return (Value & MFLAG_CastShadows)    != 0; }
    bool     GetReceiveShadows() const { return (Value & MFLAG_ReceiveShadows) != 0; }
};
