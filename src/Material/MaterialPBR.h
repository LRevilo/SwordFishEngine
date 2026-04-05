#pragma once
#include "Common.h"
#include "MaterialFlags.h"
#include <glm/glm.hpp>

struct MaterialPBR
{
    uint32_t AlbedoTextureID;
    uint32_t NormalTextureID;
    uint32_t RoughnessTextureID;
    uint32_t MetallicTextureID;                                 
    uint32_t SamplerID;
    float    Roughness;
    float    Metallic;
    float    AlphaCutoff;
    glm::vec4 BaseColor;   



    void OffsetTextureIDs(uint32_t offset)
    {
        OffsetID(AlbedoTextureID,    offset);
        OffsetID(NormalTextureID,    offset);
        OffsetID(RoughnessTextureID, offset);
    }

};