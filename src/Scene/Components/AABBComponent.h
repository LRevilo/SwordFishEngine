#pragma once
#include <cstdint>
#include <glm/glm.hpp>
struct Entity;

struct AABBComponent
{
    glm::vec3 Min { 0.f };
    glm::vec3 Max { 0.f };

    void Expand(glm::vec3 center, float radius)
    {
        Min = glm::min(Min, center - radius);
        Max = glm::max(Max, center + radius);
    }

    void Reset()
    {
        Min = glm::vec3( std::numeric_limits<float>::max());
        Max = glm::vec3(-std::numeric_limits<float>::max());
    }

    glm::vec3 Center() const { return (Min + Max) * 0.5f; }
    glm::vec3 Extents() const { return (Max - Min) * 0.5f; }
};