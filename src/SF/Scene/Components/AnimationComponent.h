#pragma once
#include <cstdint>
#include "SF/Maths/Maths.h"

namespace SF {
struct Entity;

struct AnimationComponent
{
    uint32_t ClipIndex  { UINT32_MAX };  // which clip is playing
    uint32_t PreviousClipIndex { UINT32_MAX };
    float    Time       { 0.0f };        // current playback time
    float    Speed      { 1.0f };        // playback speed multiplier
    bool     Playing    { false };
    bool     Loop       { true };
    std::vector<uint32_t> ChannelCursors; // one per channel, allocated when clip is set
};

} // namespace SF
