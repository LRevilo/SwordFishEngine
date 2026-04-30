#pragma once
#include "SF/Maths/Maths.h"

namespace SF {

struct VertexTangents
{
    Maths::Vec3  position;
    float      uv0x;
    Maths::Vec3  normal;
    float      uv0y;
    Maths::Vec4  tangent;

};

} // namespace SF
