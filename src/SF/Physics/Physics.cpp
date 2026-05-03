#include "SF/Physics/Physics.h"
#include "SF/Physics/PhysicsTypes.h"
#include "SF/Scene/Components/PhysicsComponent.h"
#include "SF/Scene/Components/TransformComponent.h"
#include "SF/Managers/HierarchyManager.h"
#include "SF/Scene/Entity.h"
#include "SF/Asset/AssetManager.h"
#include "SF/Core/Log.h"
#include "SF/Core/Timer.h"   
#include "SF/Contexts/DeviceContext.h"

namespace SF {

namespace Physics
{  


void BufferBarrier(VkCommandBuffer cmd, VkBuffer buffer, 
    VkPipelineStageFlags srcStage, VkPipelineStageFlags dstStage,
    VkAccessFlags src, VkAccessFlags dst)
{
    VkBufferMemoryBarrier barrier{ VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER };
    barrier.srcAccessMask       = src;
    barrier.dstAccessMask       = dst;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.buffer              = buffer;
    barrier.offset              = 0;
    barrier.size                = VK_WHOLE_SIZE;

    vkCmdPipelineBarrier(cmd, srcStage, dstStage, 0, 0, nullptr, 1, &barrier, 0, nullptr);
}

void UploadDirtyBodies(PhysicsContext& ctx, VkCommandBuffer cmd)
{
    uint32_t i = 0;
    while (i < MAX_PHYSICS_BODIES)
    {
        if (!ctx.DirtyBodies[i]) { i++; continue; }

        uint32_t start = i;
        while (i < MAX_PHYSICS_BODIES && ctx.DirtyBodies[i]) i++;
        uint32_t end = i;

        VkBufferCopy region{};
        region.srcOffset = start * sizeof(PhysicsBody);
        region.dstOffset = start * sizeof(PhysicsBody);
        region.size      = (end - start) * sizeof(PhysicsBody);
        vkCmdCopyBuffer(cmd, ctx.GetBuffer(PhysicsBufferID::BodyStageUpload),
                             ctx.GetBuffer(PhysicsBufferID::BodyCurrent), 1, &region);

        for (uint32_t j = start; j < end; j++)
            ctx.DirtyBodies[j] = 0;
    }
}

void CopyReadback(PhysicsContext& ctx, VkCommandBuffer cmd)
{
    BufferBarrier(cmd, ctx.GetBuffer(PhysicsBufferID::BodyNext),
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_ACCESS_SHADER_WRITE_BIT,            VK_ACCESS_TRANSFER_READ_BIT);

    VkBufferCopy region{};
    region.srcOffset = 0;
    region.dstOffset = 0;
    region.size      = sizeof(PhysicsBody) * MAX_PHYSICS_BODIES;
    vkCmdCopyBuffer(cmd, ctx.GetBuffer(PhysicsBufferID::BodyNext),
                         ctx.GetBuffer(PhysicsBufferID::BodyStageReadback), 1, &region);
}

void DispatchGridBuild(PhysicsContext& ctx, VkCommandBuffer cmd)
{
    auto& compute = ctx.ComputeResources;

    // Clear cell count buffer before building grid
    vkCmdFillBuffer(cmd, ctx.GetBuffer(PhysicsBufferID::CellCount), 0, VK_WHOLE_SIZE, 0);
    BufferBarrier(cmd, 
    ctx.GetBuffer(PhysicsBufferID::CellCount),
        VK_PIPELINE_STAGE_TRANSFER_BIT,       
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_ACCESS_TRANSFER_WRITE_BIT,          
        VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT);


    // Bounds pass
    ctx.ProfileTimer.Begin(cmd, PhysicsProfileSlot::Bounds);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, compute.BoundsPipeline);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, compute.PipelineLayout, 0, 1, &compute.DescriptorSet, 0, nullptr);
    vkCmdDispatch(cmd, (MAX_PHYSICS_BODIES + 63) / 64, 1, 1);
    ctx.ProfileTimer.End(cmd, PhysicsProfileSlot::Bounds);

    BufferBarrier(cmd, 
    ctx.GetBuffer(PhysicsBufferID::GridEntry),
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_ACCESS_SHADER_WRITE_BIT,            
        VK_ACCESS_SHADER_READ_BIT);

    BufferBarrier(cmd, 
    ctx.GetBuffer(PhysicsBufferID::BodyCurrent),
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_ACCESS_SHADER_READ_BIT,             
        VK_ACCESS_SHADER_READ_BIT);

    // Count pass
    ctx.ProfileTimer.Begin(cmd, PhysicsProfileSlot::GridCount);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, compute.GridCountPipeline);
    vkCmdDispatch(cmd, (MAX_PHYSICS_BODIES + 63) / 64, 1, 1); 
    ctx.ProfileTimer.End(cmd, PhysicsProfileSlot::GridCount);
    BufferBarrier(cmd, 
    ctx.GetBuffer(PhysicsBufferID::CellCount),
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_ACCESS_SHADER_WRITE_BIT,           
        VK_ACCESS_SHADER_READ_BIT);

    // Prefix sum pass 
    ctx.ProfileTimer.Begin(cmd, PhysicsProfileSlot::GridPrefixSum);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, compute.GridPrefixSumPipeline);
    vkCmdDispatch(cmd, 1, 1, 1);
    ctx.ProfileTimer.End(cmd, PhysicsProfileSlot::GridPrefixSum);
    BufferBarrier(cmd, 
    ctx.GetBuffer(PhysicsBufferID::CellStart),
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_ACCESS_SHADER_WRITE_BIT,            
        VK_ACCESS_SHADER_READ_BIT);

    // Scatter pass
    ctx.ProfileTimer.Begin(cmd, PhysicsProfileSlot::GridScatter);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, compute.GridScatterPipeline);
    vkCmdDispatch(cmd, (MAX_PHYSICS_BODIES + 63) / 64, 1, 1);
    ctx.ProfileTimer.End(cmd, PhysicsProfileSlot::GridScatter);
    BufferBarrier(cmd, 
    ctx.GetBuffer(PhysicsBufferID::CellBodies),
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_ACCESS_SHADER_WRITE_BIT,            
        VK_ACCESS_SHADER_READ_BIT);

    // Prefix sum again
    // No profiling
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, compute.GridPrefixSumPipeline);
    vkCmdDispatch(cmd, 1, 1, 1);
    BufferBarrier(cmd, 
    ctx.GetBuffer(PhysicsBufferID::CellStart),
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_ACCESS_SHADER_WRITE_BIT,            
        VK_ACCESS_SHADER_READ_BIT);
}

void DispatchSimulate(PhysicsContext& ctx, VkCommandBuffer cmd)
{
    auto& compute = ctx.ComputeResources;

    // Integrate
    ctx.ProfileTimer.Begin(cmd, PhysicsProfileSlot::Integrate);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, compute.IntegratePipeline);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, compute.PipelineLayout, 0, 1, &compute.DescriptorSet, 0, nullptr);
    vkCmdDispatch(cmd, (MAX_PHYSICS_BODIES + 63) / 64, 1, 1);
    ctx.ProfileTimer.End(cmd, PhysicsProfileSlot::Integrate);
    BufferBarrier(cmd, 
    ctx.GetBuffer(PhysicsBufferID::BodyCurrent),
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_ACCESS_SHADER_WRITE_BIT,            
        VK_ACCESS_SHADER_READ_BIT);

    // Collide  
    ctx.ProfileTimer.Begin(cmd, PhysicsProfileSlot::Collide);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, compute.CollidePipeline);
    vkCmdDispatch(cmd, (MAX_PHYSICS_BODIES + 63) / 64, 1, 1);  
    ctx.ProfileTimer.End(cmd, PhysicsProfileSlot::Collide);
    BufferBarrier(cmd, 
    ctx.GetBuffer(PhysicsBufferID::BodyNext),
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_ACCESS_SHADER_WRITE_BIT,            
        VK_ACCESS_SHADER_READ_BIT);

    // Finalise  
    ctx.ProfileTimer.Begin(cmd, PhysicsProfileSlot::Finalise);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, compute.FinalisePipeline);
    vkCmdDispatch(cmd, (MAX_PHYSICS_BODIES + 63) / 64, 1, 1); 
    ctx.ProfileTimer.End(cmd, PhysicsProfileSlot::Finalise);
    BufferBarrier(cmd, 
    ctx.GetBuffer(PhysicsBufferID::BodyNext),
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 
        VK_PIPELINE_STAGE_HOST_BIT,
        VK_ACCESS_SHADER_WRITE_BIT,            
        VK_ACCESS_HOST_READ_BIT);
}

void ReadbackSnapshot(PhysicsContext& ctx, Renderer::DeviceContext& deviceCtx)
{   

    auto t1 = Timer::GetGlobalTicksNS();
    auto& snapshot = *ctx.Exchange.GetProducer();

    vmaInvalidateAllocation(deviceCtx.Allocator, ctx.GetAllocatedBuffer(PhysicsBufferID::BodyStageReadback).Allocation, 0, VK_WHOLE_SIZE);
    PhysicsBody* bodies = ctx.GetMappedData<PhysicsBody>(PhysicsBufferID::BodyStageReadback);



    //LOG(" angVel={},{},{} rotation={},{},{},{}", 
    //    bodies[5].AngularVelocity.x, bodies[5].AngularVelocity.y, bodies[5].AngularVelocity.z,
    //    bodies[5].Rotation.x, bodies[5].Rotation.y, bodies[5].Rotation.z, bodies[5].Rotation.w);

    for (uint32_t i = 0; i < MAX_PHYSICS_BODIES; i++)
    {   
        if (bodies[i].MotionType == PhysicsMotionType::None) continue;
        auto& snap           = snapshot.Bodies[i]; 
        snap.Position        = bodies[i].Position;
        snap.Rotation        = bodies[i].Rotation;
        snap.Velocity        = bodies[i].Velocity;
        snap.AngularVelocity = bodies[i].AngularVelocity;
    }

    snapshot.PhysicsStepID = ctx.PhysicsStepID;
    snapshot.SceneSyncID   = ctx.SceneSyncID;

    auto t2 = Timer::GetGlobalTicksNS();  

    //LOG("ReadBack={:.3f}ms", (t2-t1)/1e6);
}


void SwapBodyBuffers(PhysicsContext& ctx, Renderer::DeviceContext& deviceCtx)
{
    std::swap(
        ctx.PhysicsBuffers[(uint32_t)PhysicsBufferID::BodyCurrent],
        ctx.PhysicsBuffers[(uint32_t)PhysicsBufferID::BodyNext]
    );

    VkDescriptorBufferInfo bufferInfos[2] = {
        { ctx.GetBuffer(PhysicsBufferID::BodyCurrent), 0, VK_WHOLE_SIZE },
        { ctx.GetBuffer(PhysicsBufferID::BodyNext),    0, VK_WHOLE_SIZE },
    };

    VkWriteDescriptorSet writes[2]{};
    writes[0].sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    writes[0].dstSet          = ctx.ComputeResources.DescriptorSet;
    writes[0].dstBinding      = (uint32_t)PhysicsBufferID::BodyCurrent;
    writes[0].descriptorCount = 1;
    writes[0].descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    writes[0].pBufferInfo     = &bufferInfos[0];

    writes[1].sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    writes[1].dstSet          = ctx.ComputeResources.DescriptorSet;
    writes[1].dstBinding      = (uint32_t)PhysicsBufferID::BodyNext;
    writes[1].descriptorCount = 1;
    writes[1].descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    writes[1].pBufferInfo     = &bufferInfos[1];

    vkUpdateDescriptorSets(deviceCtx.Device, 2, writes, 0, nullptr);
}




void Begin(PhysicsContext& ctx, Renderer::DeviceContext& deviceCtx)
{   
    ctx.PhysicsStepID++;
    //LOG("Physics::Begin - step {}", ctx.PhysicsStepID);
    uint64_t sceneSyncID = PhysicsBodyCommands::ProcessCommands(ctx);
    ctx.SceneSyncID = std::max(ctx.SceneSyncID, sceneSyncID);  


}

void Update(PhysicsContext& ctx, Renderer::DeviceContext& deviceCtx, double dt)
{
    auto& compute = ctx.ComputeResources;
    auto& cmd     = ctx.ComputeResources.CommandBuffer;

    PhysicsPushConstants pc{};
    pc.gridOrigin     = ctx.GridOrigin;
    pc.cellSize       = ctx.CellSize;
    pc.gridDimensions = ctx.GridDimensions;
    pc.totalBodies    = MAX_PHYSICS_BODIES;
    pc.deltaTime      = (float)dt;
    pc.gravity        = ctx.Gravity;    

    VkCommandBufferBeginInfo beginInfo{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(compute.CommandBuffer, &beginInfo);

    // PROFILING
    ctx.ProfileTimer.Reset(compute.CommandBuffer);


    vkCmdPushConstants(compute.CommandBuffer, compute.PipelineLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(PhysicsPushConstants), &pc);     

    auto tUpload0 = Timer::GetGlobalTicksNS();
    UploadDirtyBodies(ctx, compute.CommandBuffer); 
    auto tUpload1 = Timer::GetGlobalTicksNS(); 

    BufferBarrier(compute.CommandBuffer, 
    ctx.GetBuffer(PhysicsBufferID::BodyCurrent),
        VK_PIPELINE_STAGE_TRANSFER_BIT,     
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_ACCESS_TRANSFER_WRITE_BIT,        
        VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT);  


    DispatchGridBuild(ctx, compute.CommandBuffer);
    DispatchSimulate (ctx, compute.CommandBuffer);

    auto tRead0 = Timer::GetGlobalTicksNS();
    CopyReadback(ctx, compute.CommandBuffer);
    auto tRead1 = Timer::GetGlobalTicksNS();
    vkEndCommandBuffer(compute.CommandBuffer);

    VkSubmitInfo submitInfo{ VK_STRUCTURE_TYPE_SUBMIT_INFO };
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers    = &compute.CommandBuffer;

    auto tFence0 = Timer::GetGlobalTicksNS();
    vkQueueSubmit(ctx.Queue, 1, &submitInfo, compute.Fence);
    vkWaitForFences(deviceCtx.Device, 1, &compute.Fence, VK_TRUE, UINT64_MAX);
    vkResetFences  (deviceCtx.Device, 1, &compute.Fence); 
    auto tFence1 = Timer::GetGlobalTicksNS();


     // PROFILING
    ctx.ProfileTimer.ReadBack(deviceCtx.Device);

    static uint64_t log_throttle = 0;
    log_throttle++; 
    if ((log_throttle%64) != 0) return;   
    // LOG("Physics CPU [Upload={:.3f}ms] [FenceWait={:.3f}ms] [ReadBack={:.3f}ms]",
    //     (tUpload1 - tUpload0) / 1e6,
    //     (tFence1  - tFence0)  / 1e6, 
    //     (tRead1 - tRead0)     /1e6 
    //     );
    // LOG("Physics [Bounds={:.3f}ms] [GridCount={:.3f}ms] [PrefixSum={:.3f}ms] [Scatter={:.3f}ms] [Integrate={:.3f}ms] [Collide={:.3f}ms] [Finalise={:.3f}ms]",
    //     ctx.ProfileTimer.Ms(PhysicsProfileSlot::Bounds),
    //     ctx.ProfileTimer.Ms(PhysicsProfileSlot::GridCount),
    //     ctx.ProfileTimer.Ms(PhysicsProfileSlot::GridPrefixSum),
    //     ctx.ProfileTimer.Ms(PhysicsProfileSlot::GridScatter),
    //     ctx.ProfileTimer.Ms(PhysicsProfileSlot::Integrate),
    //     ctx.ProfileTimer.Ms(PhysicsProfileSlot::Collide),
    //     ctx.ProfileTimer.Ms(PhysicsProfileSlot::Finalise));
}


void End(PhysicsContext& ctx, Renderer::DeviceContext& deviceCtx)
{
    ReadbackSnapshot(ctx,deviceCtx);
    ctx.Exchange.Publish();
    SwapBodyBuffers(ctx, deviceCtx);
}

} // namespace Physics

} // namespace SF
