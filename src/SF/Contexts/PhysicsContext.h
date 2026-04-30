#pragma once
#include "SF/Maths/Maths.h"
#include "SF/Physics/PhysicsTypes.h"
#include "SF/Physics/PhysicsConstants.h"  
#include "SF/Managers/PhysicsBodyManager.h" 
#include "SF/Core/ThreadedExchange.h"
#include <vector>  
#include "SF/Core/SpatialGrid3D.h"
#include <volk.h>
#include "SF/Renderer/RendererTypes.h"
#include "SF/Physics/PhysicsProfileTimer.h"

namespace SF {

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

struct TriggerCollisions {
    uint32_t Count = 0;
    uint32_t Bodies[7];
};

enum class PhysicsBufferID : uint32_t {
    GridEntry,
    CellCount,
    CellStart,
    CellBodies,
    BodyCurrent,
    BodyNext,
    Shape,
    Trigger,
    ShaderBindingCount, // everything before this is shader-accessible  

    
    BodyStageUpload,
    BodyStageReadback,
    Count
};

struct PhysicsBuffer {
    VkDeviceSize              Size         = 0;
    VkBufferUsageFlags        Usage        = 0;
    VmaMemoryUsage            MemoryUsage  = VMA_MEMORY_USAGE_AUTO;;
    VmaAllocationCreateFlags  AllocFlags   = 0;
    Renderer::AllocatedBuffer Allocated    = {};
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
    std::vector<uint8_t>      DirtyBodies;
    PhysicsBodyManager        Bodies;
    std::vector<PhysicsShape> Shapes; 

    std::vector<PhysicsBuffer> PhysicsBuffers;
    PhysicsComputeResources    ComputeResources; 

    Maths::Vec3 GridOrigin {0,0,0};
    float CellSize = 16.f;
    Maths::IVec3 GridDimensions { GRID_X, GRID_Y, GRID_Z};
    float Gravity =  9.81f;




    ThreadedSlotExchange<PhysicsSnapshot>  Exchange; 


    // Last scene sync id rececived from commands
    uint64_t                               SceneSyncID   = 0;
    // Internal physics step id
    uint64_t                               PhysicsStepID = 0;




    PhysicsProfileTimer                    ProfileTimer; 

    // Helper functions
    VkBuffer GetBuffer(PhysicsBufferID id) {
        return PhysicsBuffers[(uint32_t)id].Allocated.Buffer;
    }

    Renderer::AllocatedBuffer& GetAllocatedBuffer(PhysicsBufferID id) {
        return PhysicsBuffers[(uint32_t)id].Allocated;
    }

    template<typename T>
    T* GetMappedData(PhysicsBufferID id) {
        return reinterpret_cast<T*>(PhysicsBuffers[(uint32_t)id].Allocated.pMappedData);
    }
};



namespace Physics
{
    void InitContext   (PhysicsContext& ctx, Renderer::DeviceContext& deviceCtx);
    void DestroyContext(PhysicsContext& ctx, Renderer::DeviceContext& deviceCtx);
}

} // namespace SF
