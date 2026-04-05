#pragma once
#include "Common.h"
#include <glm/glm.hpp>

struct MaterialTexture
{
    uint32_t  AlbedoTextureID;
    uint32_t  SamplerID;
    glm::vec2 _pad;
    glm::vec4 BaseColor; 


    void OffsetTextureIDs(uint32_t offset)
    {
        OffsetID(AlbedoTextureID,    offset);
    }
};