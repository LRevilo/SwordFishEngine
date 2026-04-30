#include "SF/Contexts/PhysicsContext.h" 
#include "SF/Contexts/DeviceContext.h"
#include "SF/Renderer/RenderUtils.h"
#include "SF/Renderer/ShaderUtils.h"  
#include "SF/Core/Log.h"

namespace SF {


void AllocateGpuBuffers_(PhysicsContext& ctx, Renderer::DeviceContext& deviceCtx)
{

    ctx.PhysicsBuffers.resize((uint32_t)PhysicsBufferID::Count);

    PhysicsBuffer gridEntry{};
    gridEntry.Size        = sizeof(PhysicsGridEntry) * MAX_PHYSICS_BODIES;
    gridEntry.Usage       = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    gridEntry.MemoryUsage = VMA_MEMORY_USAGE_GPU_ONLY;
    ctx.PhysicsBuffers[(uint32_t)PhysicsBufferID::GridEntry] = gridEntry;

    PhysicsBuffer cellCount{};
    cellCount.Size        = sizeof(uint32_t) * GRID_TOTAL_CELLS;
    cellCount.Usage       = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    cellCount.MemoryUsage = VMA_MEMORY_USAGE_GPU_ONLY;
    ctx.PhysicsBuffers[(uint32_t)PhysicsBufferID::CellCount] = cellCount;

    PhysicsBuffer cellStart{};
    cellStart.Size        = sizeof(uint32_t) * GRID_TOTAL_CELLS;
    cellStart.Usage       = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    cellStart.MemoryUsage = VMA_MEMORY_USAGE_GPU_ONLY;
    ctx.PhysicsBuffers[(uint32_t)PhysicsBufferID::CellStart] = cellStart;

    PhysicsBuffer cellBodies{};
    cellBodies.Size        = sizeof(uint32_t) * MAX_CELL_BODY_ENTRIES;
    cellBodies.Usage       = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    cellBodies.MemoryUsage = VMA_MEMORY_USAGE_GPU_ONLY;
    ctx.PhysicsBuffers[(uint32_t)PhysicsBufferID::CellBodies] = cellBodies;



    PhysicsBuffer bodyCurrent{};
    bodyCurrent.Size        = sizeof(PhysicsBody) * MAX_PHYSICS_BODIES;
    bodyCurrent.Usage       = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    bodyCurrent.MemoryUsage = VMA_MEMORY_USAGE_GPU_ONLY;
    ctx.PhysicsBuffers[(uint32_t)PhysicsBufferID::BodyCurrent] = bodyCurrent;

    PhysicsBuffer bodyNext{};
    bodyNext.Size        = sizeof(PhysicsBody) * MAX_PHYSICS_BODIES;
    bodyNext.Usage       = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    bodyNext.MemoryUsage = VMA_MEMORY_USAGE_GPU_ONLY;
    ctx.PhysicsBuffers[(uint32_t)PhysicsBufferID:: BodyNext] = bodyNext;



    PhysicsBuffer shape{};
    shape.Size        = sizeof(PhysicsShape) * MAX_PHYSICS_BODIES;
    shape.Usage       = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    shape.MemoryUsage = VMA_MEMORY_USAGE_AUTO;
    shape.AllocFlags  = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
    ctx.PhysicsBuffers[(uint32_t)PhysicsBufferID::Shape] = shape;

    PhysicsBuffer trigger{};
    trigger.Size        = sizeof(TriggerCollisions) * MAX_PHYSICS_BODIES;
    trigger.Usage       = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    trigger.MemoryUsage = VMA_MEMORY_USAGE_AUTO;
    trigger.AllocFlags  = VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
    ctx.PhysicsBuffers[(uint32_t)PhysicsBufferID::Trigger] = trigger;


    PhysicsBuffer bodyStageUpload{};
    bodyStageUpload.Size        = sizeof(PhysicsBody) * MAX_PHYSICS_BODIES;
    bodyStageUpload.Usage       = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    bodyStageUpload.MemoryUsage = VMA_MEMORY_USAGE_AUTO;
    bodyStageUpload.AllocFlags  = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
    ctx.PhysicsBuffers[(uint32_t)PhysicsBufferID::BodyStageUpload] = bodyStageUpload;

    PhysicsBuffer bodyStageReadback{};
    bodyStageReadback.Size        = sizeof(PhysicsBody) * MAX_PHYSICS_BODIES;
    bodyStageReadback.Usage       = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    bodyStageReadback.MemoryUsage = VMA_MEMORY_USAGE_AUTO;
    bodyStageReadback.AllocFlags  = VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
    ctx.PhysicsBuffers[(uint32_t)PhysicsBufferID::BodyStageReadback] = bodyStageReadback;    

    
    auto Allocate = [&](PhysicsBuffer& buf) {
        buf.Allocated.Size = buf.Size;

        VkBufferCreateInfo bufferInfo{ VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
        bufferInfo.size  = buf.Size;
        bufferInfo.usage = buf.Usage;

        VmaAllocationCreateInfo allocInfo{};
        allocInfo.usage = buf.MemoryUsage;
        allocInfo.flags = buf.AllocFlags;

        VmaAllocationInfo result{};
        vmaCreateBuffer(deviceCtx.Allocator, &bufferInfo, &allocInfo,
            &buf.Allocated.Buffer, &buf.Allocated.Allocation, &result);
        buf.Allocated.pMappedData = result.pMappedData;
    };

    for (auto& buf : ctx.PhysicsBuffers) {
        Allocate(buf);
    }


}

void InitBufferData_(PhysicsContext& ctx, Renderer::DeviceContext& deviceCtx)
{
    auto& compute = ctx.ComputeResources;

    VkCommandBufferBeginInfo beginInfo{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(compute.CommandBuffer, &beginInfo);

    for (auto& buf : ctx.PhysicsBuffers)
    {
        if (buf.Usage & VK_BUFFER_USAGE_TRANSFER_DST_BIT)
            vkCmdFillBuffer(compute.CommandBuffer, buf.Allocated.Buffer, 0, VK_WHOLE_SIZE, 0);
    }

    vkEndCommandBuffer(compute.CommandBuffer);

    VkSubmitInfo submitInfo{ VK_STRUCTURE_TYPE_SUBMIT_INFO };
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers    = &compute.CommandBuffer;
    vkQueueSubmit(ctx.Queue, 1, &submitInfo, compute.Fence);
    vkWaitForFences(deviceCtx.Device, 1, &compute.Fence, VK_TRUE, UINT64_MAX);
    vkResetFences  (deviceCtx.Device, 1, &compute.Fence);
}

void DestroyGpuBuffers_(PhysicsContext& ctx, Renderer::DeviceContext& deviceCtx)
{
    for (auto& buf : ctx.PhysicsBuffers)
        vmaDestroyBuffer(deviceCtx.Allocator, buf.Allocated.Buffer, buf.Allocated.Allocation);
}

void InitComputeResources_(PhysicsContext& ctx, Renderer::DeviceContext& deviceCtx)
{
    auto& compute = ctx.ComputeResources;
    uint32_t bufferCount        = (uint32_t)ctx.PhysicsBuffers.size();
    uint32_t shaderBindingCount = (uint32_t)PhysicsBufferID::ShaderBindingCount;

    uint32_t queueFamily = deviceCtx.QueueFamilies.PhysicsFamily.value();

    // Command pool
    VkCommandPoolCreateInfo poolInfo{ VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
    poolInfo.queueFamilyIndex = queueFamily;
    poolInfo.flags            = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    vkCreateCommandPool(deviceCtx.Device, &poolInfo, nullptr, &compute.CommandPool);

    // Command buffer
    VkCommandBufferAllocateInfo cmdInfo{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
    cmdInfo.commandPool        = compute.CommandPool;
    cmdInfo.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cmdInfo.commandBufferCount = 1;
    vkAllocateCommandBuffers(deviceCtx.Device, &cmdInfo, &compute.CommandBuffer);

    // Fence
    VkFenceCreateInfo fenceInfo{ VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
    vkCreateFence(deviceCtx.Device, &fenceInfo, nullptr, &compute.Fence);


    // Descriptor set layout — only shader-accessible buffers
    std::vector<VkDescriptorSetLayoutBinding> bindings(shaderBindingCount);
    for (uint32_t i = 0; i < shaderBindingCount; i++)
        bindings[i] = { i, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr };

    VkDescriptorSetLayoutCreateInfo layoutInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
    layoutInfo.bindingCount = shaderBindingCount;
    layoutInfo.pBindings    = bindings.data();
    vkCreateDescriptorSetLayout(deviceCtx.Device, &layoutInfo, nullptr, &compute.DescriptorSetLayout);


    // Pipeline layout
    VkPushConstantRange pushConstant{};
    pushConstant.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
    pushConstant.offset     = 0;
    pushConstant.size       = sizeof(PhysicsPushConstants);

    VkPipelineLayoutCreateInfo pipelineLayoutInfo{ VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
    pipelineLayoutInfo.setLayoutCount         = 1;
    pipelineLayoutInfo.pSetLayouts            = &compute.DescriptorSetLayout;
    pipelineLayoutInfo.pushConstantRangeCount = 1;
    pipelineLayoutInfo.pPushConstantRanges    = &pushConstant;
    vkCreatePipelineLayout(deviceCtx.Device, &pipelineLayoutInfo, nullptr, &compute.PipelineLayout);

    // Descriptor pool — only shader-accessible buffers
    VkDescriptorPoolSize poolSize{ VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, shaderBindingCount };
    VkDescriptorPoolCreateInfo descPoolInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
    descPoolInfo.maxSets       = 1;
    descPoolInfo.poolSizeCount = 1;
    descPoolInfo.pPoolSizes    = &poolSize;
    vkCreateDescriptorPool(deviceCtx.Device, &descPoolInfo, nullptr, &compute.DescriptorPool);

    // Allocate descriptor set
    VkDescriptorSetAllocateInfo allocInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
    allocInfo.descriptorPool     = compute.DescriptorPool;
    allocInfo.descriptorSetCount = 1;
    allocInfo.pSetLayouts        = &compute.DescriptorSetLayout;
    vkAllocateDescriptorSets(deviceCtx.Device, &allocInfo, &compute.DescriptorSet);

    // Write descriptor set — only shader-accessible buffers
    std::vector<VkDescriptorBufferInfo> bufferInfos(shaderBindingCount);
    std::vector<VkWriteDescriptorSet>   writes(shaderBindingCount);
    for (uint32_t i = 0; i < shaderBindingCount; i++)
    {
        bufferInfos[i] = { ctx.PhysicsBuffers[i].Allocated.Buffer, 0, VK_WHOLE_SIZE };
        writes[i].sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[i].dstSet          = compute.DescriptorSet;
        writes[i].dstBinding      = i;
        writes[i].descriptorCount = 1;
        writes[i].descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        writes[i].pBufferInfo     = &bufferInfos[i];
    }
    vkUpdateDescriptorSets(deviceCtx.Device, shaderBindingCount, writes.data(), 0, nullptr);

    auto CreateComputePipeline = [&](const std::string& shaderPath) -> VkPipeline
    {
        VkShaderModule module = Renderer::LoadShader(deviceCtx.Device, shaderPath, shaderc_compute_shader);
        VkComputePipelineCreateInfo pipelineInfo{ VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO };
        pipelineInfo.layout             = compute.PipelineLayout;
        pipelineInfo.stage.sType        = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        pipelineInfo.stage.stage        = VK_SHADER_STAGE_COMPUTE_BIT;
        pipelineInfo.stage.module       = module;
        pipelineInfo.stage.pName        = "main";
        VkPipeline pipeline;
        vkCreateComputePipelines(deviceCtx.Device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline);
        vkDestroyShaderModule(deviceCtx.Device, module, nullptr);
        return pipeline;
    };

    compute.BoundsPipeline        = CreateComputePipeline("Engine/shaders/physics/physics_bounds.comp");
    compute.GridCountPipeline     = CreateComputePipeline("Engine/shaders/physics/physics_grid_count.comp");
    compute.GridPrefixSumPipeline = CreateComputePipeline("Engine/shaders/physics/physics_grid_prefix_sum.comp");
    compute.GridScatterPipeline   = CreateComputePipeline("Engine/shaders/physics/physics_grid_scatter.comp");
    compute.IntegratePipeline     = CreateComputePipeline("Engine/shaders/physics/physics_integrate.comp");
    compute.CollidePipeline       = CreateComputePipeline("Engine/shaders/physics/physics_collide.comp");
    compute.FinalisePipeline      = CreateComputePipeline("Engine/shaders/physics/physics_finalise.comp");
}

void DestroyComputeResources_(PhysicsContext& ctx, Renderer::DeviceContext& deviceCtx)
{
    auto& compute = ctx.ComputeResources;
    vkDestroyPipeline(deviceCtx.Device, compute.BoundsPipeline,        nullptr);
    vkDestroyPipeline(deviceCtx.Device, compute.GridCountPipeline,     nullptr);
    vkDestroyPipeline(deviceCtx.Device, compute.GridPrefixSumPipeline, nullptr);
    vkDestroyPipeline(deviceCtx.Device, compute.GridScatterPipeline,   nullptr);
    vkDestroyPipeline(deviceCtx.Device, compute.IntegratePipeline,     nullptr);
    vkDestroyPipeline(deviceCtx.Device, compute.CollidePipeline,       nullptr);
    vkDestroyPipeline(deviceCtx.Device, compute.FinalisePipeline,      nullptr);   
    
    vkDestroyPipelineLayout(deviceCtx.Device,      compute.PipelineLayout,      nullptr);
    vkDestroyDescriptorSetLayout(deviceCtx.Device, compute.DescriptorSetLayout, nullptr);
    vkDestroyDescriptorPool(deviceCtx.Device,      compute.DescriptorPool,      nullptr);
    vkDestroyCommandPool(deviceCtx.Device,         compute.CommandPool,         nullptr);
    vkDestroyFence(deviceCtx.Device,               compute.Fence,               nullptr);
}





namespace Physics
{
    void InitContext(PhysicsContext& ctx, Renderer::DeviceContext& deviceCtx)
    {   
        ctx.Queue = deviceCtx.PhysicsQueue;

        for (int i = 0; i < 3; i++)
            ctx.Exchange.Slots[i].Bodies.resize(MAX_PHYSICS_BODIES); 

        ctx.Shapes.resize(MAX_PHYSICS_BODIES);

        ctx.DirtyBodies.resize(MAX_PHYSICS_BODIES,0);

        AllocateGpuBuffers_  (ctx, deviceCtx);
        InitComputeResources_(ctx, deviceCtx);
        InitBufferData_      (ctx, deviceCtx);

        ctx.ProfileTimer.Init(deviceCtx.Device, deviceCtx.PhysicalDevice);
        LOG("sizeof(PhysicsShape)={} sizeof(PhysicsBody)={}", sizeof(PhysicsShape), sizeof(PhysicsBody));
    }

    void DestroyContext(PhysicsContext& ctx, Renderer::DeviceContext& deviceCtx)
    {
        DestroyComputeResources_(ctx, deviceCtx);
        DestroyGpuBuffers_      (ctx, deviceCtx);
        ctx.ProfileTimer.Destroy(deviceCtx.Device);
    }
}

} // namespace SF
