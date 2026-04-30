// RenderConstants.h
#pragma once
#include <cstdint>

namespace SF {

enum class SamplerType : uint32_t
{
    LinearRepeat    = 0,
    LinearClamp     = 1,
    NearestRepeat   = 2,
    NearestClamp    = 3,
    Anisotropic     = 4,
    ShadowCompare   = 5,
    LinearBorder    = 6,

    Count           // always last — gives you the total number
};

} // namespace SF
