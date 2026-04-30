// PhysicsConstants.h
#pragma once
#include <cstdint>

namespace SF {

static constexpr uint32_t MAX_PHYSICS_BODIES    = 500'000;
static constexpr uint32_t MAX_CELLS_PER_BODY    = 8;
static constexpr uint32_t MAX_CELL_BODY_ENTRIES = MAX_PHYSICS_BODIES * MAX_CELLS_PER_BODY;
static constexpr uint32_t GRID_X                = 32;
static constexpr uint32_t GRID_Y                = 32;
static constexpr uint32_t GRID_Z                = 16;
static constexpr uint32_t GRID_TOTAL_CELLS      = GRID_X * GRID_Y * GRID_Z;

} // namespace SF
