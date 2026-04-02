#pragma once
#include <glm/glm.hpp>

struct Camera
{
    glm::vec3 Position  = { 0.0f, -4.0f, 1.0f };
    float     Yaw       = 0.0f;   // rotation around Z (left/right)
    float     Pitch     = 0.0f;   // rotation around X (up/down)
    float     Sensitivity = 0.002f;
    float     Speed       = 5.0f;
};