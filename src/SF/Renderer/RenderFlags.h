#pragma once
#include <cstdint>

namespace SF {

namespace RenderFlags
{
    static constexpr uint8_t CAST_SHADOWS    = 1 << 0;
    static constexpr uint8_t RECEIVE_SHADOWS = 1 << 1;
    static constexpr uint8_t MAIN_FRUSTUM    = 1 << 2;
    static constexpr uint8_t SHADOW_FRUSTUM  = 1 << 3;
    static constexpr uint8_t HIGHLIGHTED     = 1 << 4;
    // bits 4-7 reserved

    inline bool CastsShadows(uint8_t flags)    { return flags & CAST_SHADOWS;    }
    inline bool ReceivesShadows(uint8_t flags) { return flags & RECEIVE_SHADOWS; }
    inline bool InMainFrustum(uint8_t flags)   { return flags & MAIN_FRUSTUM;    }
    inline bool InShadowFrustum(uint8_t flags) { return flags & SHADOW_FRUSTUM;  }
    inline bool IsHighlighted(uint8_t flags)   { return flags & HIGHLIGHTED;     }


    inline void SetCastsShadows(uint8_t& flags,    bool v) { v ? flags |= CAST_SHADOWS    : flags &= ~CAST_SHADOWS;    }
    inline void SetReceivesShadows(uint8_t& flags, bool v) { v ? flags |= RECEIVE_SHADOWS : flags &= ~RECEIVE_SHADOWS; }
    inline void SetMainFrustum(uint8_t& flags,     bool v) { v ? flags |= MAIN_FRUSTUM    : flags &= ~MAIN_FRUSTUM;    }
    inline void SetShadowFrustum(uint8_t& flags,   bool v) { v ? flags |= SHADOW_FRUSTUM  : flags &= ~SHADOW_FRUSTUM;  }
    inline void SetHighlighted(uint8_t& flags,     bool v) { v ? flags |= HIGHLIGHTED     : flags &= ~HIGHLIGHTED;     }
}


} // namespace SF
