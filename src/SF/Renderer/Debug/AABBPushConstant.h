#pragma once
#include "SF/Maths/Maths.h" 

namespace SF {

struct AABBPushConstant {
    Maths::Vec3 min;
    float     _pad0;
    Maths::Vec3 max;
    uint32_t  color; // 0xRRGGBB
};

namespace AABBDebug {

inline uint32_t PackColor(uint8_t r, uint8_t g, uint8_t b) {
    return (r << 16) | (g << 8) | b;
} 

}



} // namespace SF
