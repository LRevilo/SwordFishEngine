#include "PhysicsContext.h" 
#include "DeviceContext.h"
#include "RenderUtils.h"
#include "ShaderUtils.h"


void InitGpuBuffers_(PhysicsGpuBuffers& buf, Renderer::DeviceContext& deviceCtx)
{
    buf.GridEntryBuffer = Renderer::AllocateBuffer(deviceCtx,
        sizeof(PhysicsGridEntry) * MAX_PHYSICS_BODIES,
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VMA_MEMORY_USAGE_CPU_TO_GPU);

    buf.CellCountBuffer = Renderer::AllocateBuffer(deviceCtx,
        sizeof(uint32_t) * GRID_TOTAL_CELLS,
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        VMA_MEMORY_USAGE_GPU_ONLY);

    buf.CellStartBuffer = Renderer::AllocateBuffer(deviceCtx,
        sizeof(uint32_t) * GRID_TOTAL_CELLS,
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        VMA_MEMORY_USAGE_GPU_ONLY);

    buf.CellBodiesBuffer = Renderer::AllocateBuffer(deviceCtx,
        sizeof(uint32_t) * MAX_CELL_BODY_ENTRIES,
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VMA_MEMORY_USAGE_GPU_ONLY);

    buf.BodyBufferA = Renderer::AllocateBuffer(deviceCtx,
        sizeof(PhysicsBody) * MAX_PHYSICS_BODIES,
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VMA_MEMORY_USAGE_CPU_TO_GPU);

    buf.BodyBufferB = Renderer::AllocateBuffer(deviceCtx,
        sizeof(PhysicsBody) * MAX_PHYSICS_BODIES,
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VMA_MEMORY_USAGE_GPU_ONLY);

    buf.ShapeBuffer = Renderer::AllocateBuffer(deviceCtx,
        sizeof(PhysicsShape) * MAX_PHYSICS_BODIES,
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VMA_MEMORY_USAGE_CPU_TO_GPU);
}

void DestroyGpuBuffers_(PhysicsGpuBuffers& buf, Renderer::DeviceContext& deviceCtx)
{
    Renderer::DeallocateBuffer(deviceCtx, buf.GridEntryBuffer);
    Renderer::DeallocateBuffer(deviceCtx, buf.CellCountBuffer);
    Renderer::DeallocateBuffer(deviceCtx, buf.CellStartBuffer);
    Renderer::DeallocateBuffer(deviceCtx, buf.CellBodiesBuffer);
    Renderer::DeallocateBuffer(deviceCtx, buf.BodyBufferA);
    Renderer::DeallocateBuffer(deviceCtx, buf.BodyBufferB);
    Renderer::DeallocateBuffer(deviceCtx, buf.ShapeBuffer);
}

void InitComputeResources_(PhysicsContext& ctx, Renderer::DeviceContext& deviceCtx)
{
    auto& compute = ctx.ComputeResources;
    auto& buf     = ctx.GpuBuffers;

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

    // Descriptor set layout
    VkDescriptorSetLayoutBinding bindings[] = {
        { 0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr }, // GridEntryBuffer
        { 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr }, // CellCountBuffer
        { 2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr }, // CellStartBuffer
        { 3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr }, // CellBodiesBuffer
        { 4, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr }, // BodyBufferA
        { 5, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr }, // BodyBufferB
        { 6, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr }, // ShapeBuffer
    };

    VkDescriptorSetLayoutCreateInfo layoutInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
    layoutInfo.bindingCount = 7;
    layoutInfo.pBindings    = bindings;
    vkCreateDescriptorSetLayout(deviceCtx.Device, &layoutInfo, nullptr, &compute.DescriptorSetLayout);

    // Pipeline layout
    VkPushConstantRange pushConstant{};
    pushConstant.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
    pushConstant.offset     = 0;
    pushConstant.size       = 128;

    VkPipelineLayoutCreateInfo pipelineLayoutInfo{ VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
    pipelineLayoutInfo.setLayoutCount         = 1;
    pipelineLayoutInfo.pSetLayouts            = &compute.DescriptorSetLayout;
    pipelineLayoutInfo.pushConstantRangeCount = 1;
    pipelineLayoutInfo.pPushConstantRanges    = &pushConstant;
    vkCreatePipelineLayout(deviceCtx.Device, &pipelineLayoutInfo, nullptr, &compute.PipelineLayout);

    // Descriptor pool
    VkDescriptorPoolSize poolSize{ VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 7 };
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

    // Write descriptor set — A=read, B=write initially
    VkDescriptorBufferInfo bufferInfos[] = {
        { buf.GridEntryBuffer.Buffer,  0, VK_WHOLE_SIZE }, // binding 0
        { buf.CellCountBuffer.Buffer,  0, VK_WHOLE_SIZE }, // binding 1
        { buf.CellStartBuffer.Buffer,  0, VK_WHOLE_SIZE }, // binding 2
        { buf.CellBodiesBuffer.Buffer, 0, VK_WHOLE_SIZE }, // binding 3
        { buf.BodyBufferA.Buffer,      0, VK_WHOLE_SIZE }, // binding 4
        { buf.BodyBufferB.Buffer,      0, VK_WHOLE_SIZE }, // binding 5
        { buf.ShapeBuffer.Buffer,      0, VK_WHOLE_SIZE }, // binding 6
    };

    VkWriteDescriptorSet writes[7]{};
    for (uint32_t i = 0; i < 7; i++) {
        writes[i].sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[i].dstSet          = compute.DescriptorSet;
        writes[i].dstBinding      = i;
        writes[i].descriptorCount = 1;
        writes[i].descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        writes[i].pBufferInfo     = &bufferInfos[i];
    }
    vkUpdateDescriptorSets(deviceCtx.Device, 7, writes, 0, nullptr);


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

compute.BoundsPipeline       = CreateComputePipeline("shaders/physics/physics_bounds.comp");
compute.GridCountPipeline    = CreateComputePipeline("shaders/physics/physics_grid_count.comp");
compute.GridPrefixSumPipeline= CreateComputePipeline("shaders/physics/physics_grid_prefix_sum.comp");
compute.GridScatterPipeline  = CreateComputePipeline("shaders/physics/physics_grid_scatter.comp");
compute.IntegratePipeline    = CreateComputePipeline("shaders/physics/physics_integrate.comp");
compute.BroadPhasePipeline   = CreateComputePipeline("shaders/physics/physics_broad_phase.comp");
compute.NarrowPhasePipeline  = CreateComputePipeline("shaders/physics/physics_narrow_phase.comp");


}

void DestroyComputeResources_(PhysicsContext& ctx, Renderer::DeviceContext& deviceCtx)
{
    auto& compute = ctx.ComputeResources;
    vkDestroyPipeline(deviceCtx.Device, compute.GridCountPipeline,     nullptr);
    vkDestroyPipeline(deviceCtx.Device, compute.GridPrefixSumPipeline, nullptr);
    vkDestroyPipeline(deviceCtx.Device, compute.GridScatterPipeline,   nullptr);
    vkDestroyPipeline(deviceCtx.Device, compute.IntegratePipeline,     nullptr);
    vkDestroyPipeline(deviceCtx.Device, compute.BroadPhasePipeline,    nullptr);
    vkDestroyPipeline(deviceCtx.Device, compute.NarrowPhasePipeline,   nullptr);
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

        for (int i = 0; i < 3; i++) {
            ctx.Exchange.Slots[i].Bodies.resize(MAX_PHYSICS_BODIES); 
        }

        ctx.GridEntries.resize(MAX_PHYSICS_BODIES);
        ctx.Shapes.resize(MAX_PHYSICS_BODIES);

    InitGpuBuffers_(ctx.GpuBuffers, deviceCtx);
    InitComputeResources_(ctx, deviceCtx);

    }

    void DestroyContext(PhysicsContext& ctx, Renderer::DeviceContext& deviceCtx)
    {

        DestroyComputeResources_(ctx, deviceCtx);
        DestroyGpuBuffers_(ctx.GpuBuffers, deviceCtx);


    }
}