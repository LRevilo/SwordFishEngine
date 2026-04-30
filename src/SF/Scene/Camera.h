#pragma once
#include "SF/Maths/Maths.h"

namespace SF {

struct Camera
{
    Maths::Vec3 Position  = { 0.0f, 0.0f, 0.0f };
    float     Yaw       = 0.0f;   // rotation around Z (left/right)
    float     Pitch     = 0.0f;   // rotation around X (up/down)
    float     Sensitivity = 0.002f;
    float     Speed       = 5.0f;
};

} // namespace SF
