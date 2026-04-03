#pragma once
#include <glm/glm.hpp>
#include <cstdint>  

struct MaterialPBR
{
    uint32_t AlbedoTextureID;
    uint32_t NormalTextureID;
    uint32_t RoughnessTextureID;
    uint32_t MetallicTextureID;                                 
    uint32_t SamplerID;
    float    Roughness;
    float    Metallic;
    float    _pad;
    glm::vec4 BaseColor;
};