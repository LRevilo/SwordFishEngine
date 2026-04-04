#pragma once
#include <glm/glm.hpp>

struct VertexFull
{
    glm::vec3  position;
    float      uv0x;
    glm::vec3  normal;
    float      uv0y;
    glm::vec4  tangent;
    glm::vec2  uv1;
    glm::vec2  _pad;
    glm::uvec4 joints;
    glm::vec4  weights;
};