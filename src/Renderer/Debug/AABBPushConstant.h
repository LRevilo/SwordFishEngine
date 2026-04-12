#pragma once
#include <glm/glm.hpp> 

struct AABBPushConstant {
    glm::vec3 min;
    float     _pad0;
    glm::vec3 max;
    uint32_t  color; // 0xRRGGBB
};

namespace AABBDebug {

inline uint32_t PackColor(uint8_t r, uint8_t g, uint8_t b) {
    return (r << 16) | (g << 8) | b;
} 

}

