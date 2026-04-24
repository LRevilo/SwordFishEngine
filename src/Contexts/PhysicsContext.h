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
    std::vector<PhysicsBody>         Bodies;
    uint64_t                         SceneSyncID;
    uint64_t                         PhysicsStepID;
    double                           StepInterval;
};



// ---------------------------------------------------------------------------
// GPU buffers
// ---------------------------------------------------------------------------

struct PhysicsGridEntry {
    Maths::IVec3 CellMin;
    int32_t      IsValid;
    Maths::IVec3 CellMax;
    int32_t      InGrid;
};

struct PhysicsGpuBuffers {
    // Uploaded from CPU each frame
    Renderer::AllocatedBuffer GridEntryBuffer;   // PhysicsGridEntry[MAX_PHYSICS_BODIES]  



    Renderer::AllocatedBuffer* BodyBufferRead  = nullptr;
    Renderer::AllocatedBuffer* BodyBufferWrite = nullptr;


    Renderer::AllocatedBuffer BodyBufferA;
    Renderer::AllocatedBuffer BodyBufferB;
    Renderer::AllocatedBuffer ShapeBuffer;        // GpuPhysicsBody[MAX_PHYSICS_BODIES]     

    // GPU only — grid structure built each frame
    Renderer::AllocatedBuffer CellCountBuffer;   // uint[GRID_TOTAL_CELLS]
    Renderer::AllocatedBuffer CellStartBuffer;   // uint[GRID_TOTAL_CELLS]
    Renderer::AllocatedBuffer CellBodiesBuffer;  // uint[MAX_CELL_BODY_ENTRIES]

    // Written by GPU, read by CPU
    Renderer::AllocatedBuffer SnapshotBuffer;    // PhysicsBodySnapshot[MAX_PHYSICS_BODIES]
};

struct PhysicsComputeResources {
    VkDescriptorSetLayout DescriptorSetLayout { VK_NULL_HANDLE };
    VkPipelineLayout      PipelineLayout      { VK_NULL_HANDLE };
    VkDescriptorPool      DescriptorPool      { VK_NULL_HANDLE };
    VkDescriptorSet       DescriptorSet       { VK_NULL_HANDLE };

    VkPipeline BoundsPipeline        { VK_NULL_HANDLE };
    VkPipeline GridCountPipeline     { VK_NULL_HANDLE };
    VkPipeline GridPrefixSumPipeline { VK_NULL_HANDLE };
    VkPipeline GridScatterPipeline   { VK_NULL_HANDLE };
    VkPipeline IntegratePipeline     { VK_NULL_HANDLE };
    VkPipeline CollidePipeline       { VK_NULL_HANDLE };
    VkPipeline FinalisePipeline      { VK_NULL_HANDLE };

    VkCommandPool   CommandPool   { VK_NULL_HANDLE };
    VkCommandBuffer CommandBuffer { VK_NULL_HANDLE };
    VkFence         Fence         { VK_NULL_HANDLE };
};

struct PhysicsContext { 

    VkQueue Queue     = VK_NULL_HANDLE;

    // Share the same layout/indices between bodies and shapes
    PhysicsBodyManager        Bodies;
    std::vector<PhysicsShape> Shapes; 


    PhysicsGpuBuffers          GpuBuffers;
    PhysicsComputeResources    ComputeResources; 

    Maths::Vec3 GridOrigin {0,0,0};
    float CellSize = 16.f;
    Maths::IVec3 GridDimensions { 16, 16, 8 };
    float Gravity =  9.81f;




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