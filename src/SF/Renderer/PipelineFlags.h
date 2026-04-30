#pragma once
#include <cstdint>

namespace SF {

enum class BlendMode : uint8_t
{
    Opaque      = 0,
    Masked      = 1,
    Translucent = 2,
    Additive    = 3,
};

namespace PipelineFlags
{
    static constexpr uint8_t BLEND_MODE_MASK   = 0x3 << 0; // bits 0-1
    static constexpr uint8_t BLEND_MODE_SHIFT  = 0; 
    
    static constexpr uint8_t DOUBLE_SIDED_BIT  = 1 << 2;   // bit 2
    static constexpr uint8_t WIREFRAME_BIT     = 1 << 3;   // bit 3
    // bits 4-7 reserved

    inline BlendMode GetBlendMode(uint8_t flags)            { return (BlendMode)((flags & BLEND_MODE_MASK) >> BLEND_MODE_SHIFT); }
    inline bool      IsDoubleSided(uint8_t flags)           { return flags & DOUBLE_SIDED_BIT; }
    inline bool      IsWireframe(uint8_t flags)             { return flags & WIREFRAME_BIT; }

    //inline uint8_t   SetBlendMode(uint8_t flags, BlendMode b) { return (flags & ~BLEND_MODE_MASK) | (((uint8_t)b & 0x3) << BLEND_MODE_SHIFT); }
    //inline uint8_t   SetDoubleSided(uint8_t flags, bool v)    { return v ? flags | DOUBLE_SIDED_BIT  : flags & ~DOUBLE_SIDED_BIT;  }
    //inline uint8_t   SetWireframe(uint8_t flags, bool v)      { return v ? flags | WIREFRAME_BIT     : flags & ~WIREFRAME_BIT;     }  

    
    inline void   SetBlendMode(uint8_t& flags, BlendMode b) { flags =  (flags & ~BLEND_MODE_MASK) | (((uint8_t)b & 0x3) << BLEND_MODE_SHIFT); }
    inline void   SetDoubleSided(uint8_t& flags, bool v)    { flags =  v ? flags | DOUBLE_SIDED_BIT  : flags & ~DOUBLE_SIDED_BIT;  }
    inline void   SetWireframe(uint8_t& flags, bool v)      { flags =  v ? flags | WIREFRAME_BIT     : flags & ~WIREFRAME_BIT;     }
}

} // namespace SF
