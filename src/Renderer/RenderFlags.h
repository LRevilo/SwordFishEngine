#pragma once
#include <cstdint>

namespace RenderFlags
{
    static constexpr uint8_t CAST_SHADOWS    = 1 << 0;
    static constexpr uint8_t RECEIVE_SHADOWS = 1 << 1;
    static constexpr uint8_t MAIN_FRUSTUM    = 1 << 2;
    static constexpr uint8_t SHADOW_FRUSTUM  = 1 << 3;
    // bits 4-7 reserved

    inline bool CastsShadows(uint8_t flags)    { return flags & CAST_SHADOWS;    }
    inline bool ReceivesShadows(uint8_t flags) { return flags & RECEIVE_SHADOWS; }
    inline bool InMainFrustum(uint8_t flags)   { return flags & MAIN_FRUSTUM;    }
    inline bool InShadowFrustum(uint8_t flags) { return flags & SHADOW_FRUSTUM;  }
}