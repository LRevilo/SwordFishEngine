#pragma once
#include "Maths.h"
#include "PhysicsTypes.h"
#include "PhysicsConstants.h"  
#include "PhysicsBodyManager.h" 
#include "ThreadedExchange.h"
#include <vector>  
#include "SpatialGrid3D.h"
#include <volk.h>
#include "RendererTypes.h"

namespace Renderer {
    struct DeviceContext;
}

// ---------------------------------------------------------------------------
// Snapshot — written by physics thread, read by app thread
// ---------------------------------------------------------------------------

struct PhysicsSnapshot {
    std::vector<PhysicsBody> Bodies;
    uint64_t                         SceneSyncID;
    uint64_t                         PhysicsStepID;
    double                           StepInterval;
};



struct PhysicsGridEntry {
    Maths::IVec3 CellMin {};
    bool         IsValid { false };
    Maths::IVec3 CellMax {};
    bool         InGrid  { false };
};

// ---------------------------------------------------------------------------
// GPU buffers
// ---------------------------------------------------------------------------

struct PhysicsGpuBuffers {
    // Uploaded from CPU each frame
    Renderer::AllocatedBuffer GridEntryBuffer;   // PhysicsGridEntry[MAX_PHYSICS_BODIES]
    Renderer::AllocatedBuffer BodyBuffer;        // GpuPhysicsBody[MAX_PHYSICS_BODIES]

    // GPU only — grid structure built each frame
    Renderer::AllocatedBuffer CellCountBuffer;   // uint[GRID_TOTAL_CELLS]
    Renderer::AllocatedBuffer CellStartBuffer;   // uint[GRID_TOTAL_CELLS]
    Renderer::AllocatedBuffer CellBodiesBuffer;  // uint[MAX_CELL_BODY_ENTRIES]

    // Written by GPU, read by CPU
    Renderer::AllocatedBuffer SnapshotBuffer;    // PhysicsBodySnapshot[MAX_PHYSICS_BODIES]
};

struct PhysicsContext { 

    VkQueue Queue     = VK_NULL_HANDLE;

    // Share the same layout/indices between bodies and shapes
    PhysicsBodyManager        Bodies;
    std::vector<PhysicsShape> Shapes; 


    std::vector<PhysicsGridEntry>  GridEntries;
    SpatialGrid3D<uint32_t, GRID_X, GRID_Y, GRID_Z> Grid;

    PhysicsGpuBuffers                      GpuBuffers;

    ThreadedSlotExchange<PhysicsSnapshot>  Exchange; 


    // Last scene sync id rececived from commands
    uint64_t                               SceneSyncID   = 0;
    // Internal physics step id
    uint64_t                               PhysicsStepID = 0;
};



namespace Physics
{
    void InitContext   (PhysicsContext& ctx, Renderer::DeviceContext& deviceCtx);
    void DestroyContext(PhysicsContext& ctx, Renderer::DeviceContext& deviceCtx);
}