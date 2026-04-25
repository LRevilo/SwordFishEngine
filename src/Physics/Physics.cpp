#include "Physics.h"
#include "PhysicsTypes.h"
#include "PhysicsComponent.h"
#include "TransformComponent.h"
#include "HierarchyManager.h"
#include "Entity.h"
#include "AssetManager.h"
#include "Log.h"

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
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, compute.BoundsPipeline);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, compute.PipelineLayout, 0, 1, &compute.DescriptorSet, 0, nullptr);
    vkCmdDispatch(cmd, (MAX_PHYSICS_BODIES + 63) / 64, 1, 1);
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
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, compute.GridCountPipeline);
    vkCmdDispatch(cmd, (MAX_PHYSICS_BODIES + 63) / 64, 1, 1);
    BufferBarrier(cmd, 
    ctx.GetBuffer(PhysicsBufferID::CellCount),
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_ACCESS_SHADER_WRITE_BIT,           
        VK_ACCESS_SHADER_READ_BIT);

    // Prefix sum pass
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, compute.GridPrefixSumPipeline);
    vkCmdDispatch(cmd, 1, 1, 1);
    BufferBarrier(cmd, 
    ctx.GetBuffer(PhysicsBufferID::CellStart),
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_ACCESS_SHADER_WRITE_BIT,            
        VK_ACCESS_SHADER_READ_BIT);

    // Scatter pass
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, compute.GridScatterPipeline);
    vkCmdDispatch(cmd, (MAX_PHYSICS_BODIES + 63) / 64, 1, 1);
    BufferBarrier(cmd, 
    ctx.GetBuffer(PhysicsBufferID::CellBodies),
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_ACCESS_SHADER_WRITE_BIT,            
        VK_ACCESS_SHADER_READ_BIT);

    // Prefix sum again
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
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, compute.IntegratePipeline);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, compute.PipelineLayout, 0, 1, &compute.DescriptorSet, 0, nullptr);
    vkCmdDispatch(cmd, (MAX_PHYSICS_BODIES + 63) / 64, 1, 1);
    BufferBarrier(cmd, 
    ctx.GetBuffer(PhysicsBufferID::BodyCurrent),
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_ACCESS_SHADER_WRITE_BIT,            
        VK_ACCESS_SHADER_READ_BIT);

    // Collide
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, compute.CollidePipeline);
    vkCmdDispatch(cmd, (MAX_PHYSICS_BODIES + 63) / 64, 1, 1);
    BufferBarrier(cmd, 
    ctx.GetBuffer(PhysicsBufferID::BodyNext),
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_ACCESS_SHADER_WRITE_BIT,            
        VK_ACCESS_SHADER_READ_BIT);

    // Finalise
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, compute.FinalisePipeline);
    vkCmdDispatch(cmd, (MAX_PHYSICS_BODIES + 63) / 64, 1, 1);
    BufferBarrier(cmd, 
    ctx.GetBuffer(PhysicsBufferID::BodyNext),
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 
        VK_PIPELINE_STAGE_HOST_BIT,
        VK_ACCESS_SHADER_WRITE_BIT,            
        VK_ACCESS_HOST_READ_BIT);
}

void ReadbackSnapshot(PhysicsContext& ctx, Renderer::DeviceContext& deviceCtx)
{   
    vmaInvalidateAllocation(deviceCtx.Allocator, ctx.GetAllocatedBuffer(PhysicsBufferID::BodyNext).Allocation, 0, VK_WHOLE_SIZE);

    auto& snapshot = *ctx.Exchange.GetProducer();
    PhysicsBody* bodies = ctx.GetMappedData<PhysicsBody>(PhysicsBufferID::BodyNext);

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

    vkCmdPushConstants(compute.CommandBuffer, compute.PipelineLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(PhysicsPushConstants), &pc);

    DispatchGridBuild(ctx, compute.CommandBuffer);
    DispatchSimulate (ctx, compute.CommandBuffer);

    vkEndCommandBuffer(compute.CommandBuffer);

    VkSubmitInfo submitInfo{ VK_STRUCTURE_TYPE_SUBMIT_INFO };
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers    = &compute.CommandBuffer;
    vkQueueSubmit(ctx.Queue, 1, &submitInfo, compute.Fence);

    vkWaitForFences(deviceCtx.Device, 1, &compute.Fence, VK_TRUE, UINT64_MAX);
    vkResetFences  (deviceCtx.Device, 1, &compute.Fence);
}


void End(PhysicsContext& ctx, Renderer::DeviceContext& deviceCtx)
{
    ReadbackSnapshot(ctx,deviceCtx);
    ctx.Exchange.Publish();
    SwapBodyBuffers(ctx, deviceCtx);
}

} // namespace Physics