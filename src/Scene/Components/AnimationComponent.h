#pragma once
#include <cstdint>
#include "Maths.h"
struct Entity;

struct AnimationComponent
{
    uint32_t ClipIndex  { UINT32_MAX };  // which clip is playing
    float    Time       { 0.0f };        // current playback time
    float    Speed      { 1.0f };        // playback speed multiplier
    bool     Playing    { false };
    bool     Loop       { true };
};