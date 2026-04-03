#pragma once
#include <glm/glm.hpp>

struct VertexFull
{
    glm::vec3  position;
    float      _pad0;
    glm::vec3  normal;
    float      _pad1;
    glm::vec4  tangent;
    glm::vec2  uv0;
    glm::vec2  uv1;
    glm::uvec4 joints;
    glm::vec4  weights;
};