#pragma once
#include "Common.h"
#include "MaterialFlags.h"
#include <glm/glm.hpp>

struct MaterialPBR
{
    uint32_t      AlbedoTextureID   { INVALID_ID };
    uint32_t      NormalTextureID   { INVALID_ID };
    uint32_t      ORMTextureID      { INVALID_ID };
    uint32_t      EmissiveTextureID { INVALID_ID };
    uint32_t      SamplerID         { 0 };
    float         Roughness         { 1.0f };
    float         Metallic          { 1.0f };
    MaterialFlags Flags             {};
    glm::vec4     BaseColor         { 1.0f };
    glm::vec4     EmissiveFactor    { 0.0f };




    void OffsetTextureIDs(uint32_t offset)
    {
        OffsetID(AlbedoTextureID,    offset);
        OffsetID(NormalTextureID,    offset);
        OffsetID(ORMTextureID,       offset);
        OffsetID(EmissiveTextureID,  offset);
    }

};