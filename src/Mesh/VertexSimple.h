#pragma once
#include <glm/glm.hpp>

struct VertexSimple
{
    glm::vec3 position;
    float     _pad0;
    glm::vec3 normal;
    float     _pad1;
    glm::vec2 uv0;
    glm::vec2 _pad2;
};