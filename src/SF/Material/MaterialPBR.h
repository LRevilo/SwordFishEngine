#pragma once
#include "SF/Core/Common.h"
#include "SF/Maths/Maths.h"

namespace SF {

struct MaterialPBR
{
    uint32_t      AlbedoTextureID   { INVALID_ID };
    uint32_t      NormalTextureID   { INVALID_ID };
    uint32_t      ORMTextureID      { INVALID_ID };
    uint32_t      EmissiveTextureID { INVALID_ID };
    uint32_t      SamplerID         { 0 };
    float         Roughness         { 1.0f };
    float         Metallic          { 1.0f };
    float         Custom            { 0.f  };
    Maths::Vec4   BaseColor         { 1.0f };
    Maths::Vec4   EmissiveFactor    { 0.0f };


    void OffsetTextureIDs(uint32_t offset)
    {
        OffsetID(AlbedoTextureID,    offset);
        OffsetID(NormalTextureID,    offset);
        OffsetID(ORMTextureID,       offset);
        OffsetID(EmissiveTextureID,  offset);
    }

};

} // namespace SF
