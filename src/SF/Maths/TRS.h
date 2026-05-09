#pragma once
#include "SF/Maths/Maths.h"
namespace SF {

struct TRS
{
    Maths::Vec3 Translation {};
    Maths::Quat Rotation    {};
    Maths::Vec3 Scale       { 1.f, 1.f, 1.f };

    Maths::Mat4 ToMatrix() const
    {
        return Maths::Mat4FromTRS(Translation, Rotation, Scale);
    }
};


}