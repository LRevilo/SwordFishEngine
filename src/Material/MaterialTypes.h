#pragma once
#include <glm/glm.hpp>
#include <cstdint>
#include "PoolSpan.h"

enum class MaterialType : uint32_t
{
    PBR     = 0,
    Texture = 1,
    Unlit   = 2,
    Count
};


struct PBRMaterialData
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


struct TextureMaterialData
{
    uint32_t  AlbedoTextureID = 0;
    uint32_t  SamplerID   = 0;
    glm::vec2 _pad        = {};
    glm::vec4 BaseColor   = {1,1,1,1};
}; 

struct UnlitMaterialData
{
    glm::vec4 BaseColor = {1,1,1,1};
}; 

using MaterialData = std::variant<
    PBRMaterialData, 
    TextureMaterialData, 
    UnlitMaterialData
>;  


struct MaterialInstance
{
    MaterialData       Data;  // variant
    PoolSpan<uint32_t> ByteSpan; // byte offset and size in GPU buffer
};