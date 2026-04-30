#pragma once
#include "SF/Core/Common.h"
#include <cstdint>

namespace SF {

// A typed handle into a contiguous block of slots in a PoolArray.
// Stores a start index and count — does not own any data.
template<typename T>
struct PoolSpan {

    uint32_t Start = INVALID_ID;
    uint32_t Count = 0;

    bool IsValid() const { return Start != INVALID_ID && Count > 0; }
};

} // namespace SF
