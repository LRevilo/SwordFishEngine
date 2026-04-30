#pragma once
#include "SF/Maths/Maths.h"

namespace SF {

struct VertexFull
{
    Maths::Vec3  position;
    float      uv0x;
    Maths::Vec3  normal;
    float      uv0y;
    Maths::Vec4  tangent;
    Maths::Vec2  uv1;
    Maths::Vec2  _pad;
    Maths::UVec4 joints;
    Maths::Vec4  weights;
};

} // namespace SF
