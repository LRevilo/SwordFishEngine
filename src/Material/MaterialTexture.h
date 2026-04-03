#pragma once
#include <glm/glm.hpp>
#include <cstdint>

struct MaterialTexture
{
    uint32_t  AlbedoTextureID;
    uint32_t  SamplerID;
    glm::vec2 _pad;
    glm::vec4 BaseColor;
};