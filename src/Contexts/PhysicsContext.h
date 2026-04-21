#pragma once
#include "Maths.h"
#include "PhysicsTypes.h"
#include "PhysicsBodyManager.h" 
#include "ThreadedExchange.h"
#include <vector>  
#include "SpatialGrid3D.h"
#include <volk.h>

namespace Renderer {struct DeviceContext;}

// ---------------------------------------------------------------------------
// Snapshot — written by physics thread, read by app thread
// ---------------------------------------------------------------------------

struct PhysicsBodySnapshot {
    Maths::Vec3 Position;
    float       _pad0;          // for future use
    Maths::Quat Rotation;
    Maths::Vec3 Velocity;
    float       _pad1;          // for future use
    Maths::Vec3 AngularVelocity;
    float       _pad2;          // for future use
};

struct PhysicsSnapshot {
    std::vector<PhysicsBodySnapshot> Bodies;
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



struct PhysicsContext { 

    VkQueue Queue     = VK_NULL_HANDLE;

    PhysicsBodyManager                     Bodies; 

    std::vector<PhysicsGridEntry>  GridEntries;
    SpatialGrid3D<uint32_t, 16, 16, 8> Grid;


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