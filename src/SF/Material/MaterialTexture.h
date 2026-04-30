#pragma once
#include "SF/Core/Common.h"
#include "SF/Maths/Maths.h"

namespace SF {

struct MaterialTexture
{
    uint32_t  AlbedoTextureID;
    uint32_t  SamplerID;
    Maths::Vec2 _pad;
    Maths::Vec4 BaseColor; 


    void OffsetTextureIDs(uint32_t offset)
    {
        OffsetID(AlbedoTextureID,    offset);
    }
};

} // namespace SF
