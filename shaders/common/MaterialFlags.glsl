// MaterialFlags.glsl
#ifndef MATERIAL_FLAGS_GLSL
#define MATERIAL_FLAGS_GLSL

// Bits 0-7:   AlphaCutoff (0-255)
// Bits 8-9:   AlphaMode   (0=Opaque, 1=Mask, 2=Blend)
// Bit  10:    DoubleSided
// Bit  11:    CastShadows
// Bit  12:    ReceiveShadows
// Bits 13-31: reserved

const uint MFLAG_DoubleSided    = 1 << 10;
const uint MFLAG_CastShadows    = 1 << 11;
const uint MFLAG_ReceiveShadows = 1 << 12;

float GetAlphaCutoff(uint flags)    { return float(flags & 0xFF) / 255.0; }
uint  GetAlphaMode(uint flags)      { return (flags >> 8) & 0x3; }
bool  GetDoubleSided(uint flags)    { return (flags & MFLAG_DoubleSided)    != 0; }
bool  GetCastShadows(uint flags)    { return (flags & MFLAG_CastShadows)    != 0; }
bool  GetReceiveShadows(uint flags) { return (flags & MFLAG_ReceiveShadows) != 0; }

#endif