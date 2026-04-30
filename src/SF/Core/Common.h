#pragma once
#include <cstdint>

namespace SF {

static constexpr uint32_t INVALID_ID = UINT32_MAX; 

inline void OffsetID(uint32_t& id, uint32_t offset) {
    id = (id + offset) < id ? INVALID_ID : id + offset;
}

} // namespace SF
