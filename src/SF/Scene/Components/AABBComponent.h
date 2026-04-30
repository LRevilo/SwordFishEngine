#pragma once
#include <cstdint>
#include "SF/Maths/Maths.h"

namespace SF {
struct Entity;

struct AABBComponent
{
    Maths::Vec3 Min { 0.f };
    Maths::Vec3 Max { 0.f };

    void Expand(Maths::Vec3 center, float radius)
    {
        Min = Maths::Min(Min, center - Maths::Vec3(radius));
        Max = Maths::Max(Max, center + Maths::Vec3(radius));
    }

    void Reset()
    {
        Min = Maths::Vec3( std::numeric_limits<float>::max());
        Max = Maths::Vec3(-std::numeric_limits<float>::max());
    }

    Maths::Vec3 Center() const { return (Min + Max) * 0.5f; }
    Maths::Vec3 Extents() const { return (Max - Min) * 0.5f; }
};

} // namespace SF
