#include "RenderContext.h"
#include "PresentContext.h"
#include "SceneContext.h" 
#include "RenderUtils.h"
#include "ShaderUtils.h"
#include "RenderConstants.h"   
#include "Timer.h"
#include "Log.h"   

#include <cstring>
#include <iostream>

// ---------------------------------------------------------------------------
// Internal helpers
// ---------------------------------------------------------------------------

namespace {

// --- INIT ---
void CreateCommandInfrastructure_(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev) {
    // Main command pool — reset individual buffers per frame
    VkCommandPoolCreateInfo poolInfo{ VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
    poolInfo.flags            = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    poolInfo.queueFamilyIndex = dev.QueueFamilies.GraphicsFamily.value();

    if (VK_OK(vkCreateCommandPool(dev.Device, &poolInfo, nullptr, &ctx.CommandPool))) {
        VkCommandPool p = ctx.CommandPool;
        VkDevice      d = dev.Device;
        ctx.Deletions.PushFunction([d, p]() { vkDestroyCommandPool(d, p, nullptr); });
    }
}

void CreateFrameSlots_(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev) { 
    const uint32_t frameCount = ctx.FrameContextCount;

    VkFenceCreateInfo fenceInfo{ VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT; // Start signalled so first wait doesn't block

    VkCommandBufferAllocateInfo allocInfo{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
    allocInfo.commandPool        = ctx.CommandPool;
    allocInfo.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandBufferCount = 1;


    uint32_t width  = ctx.TargetWidth.load(std::memory_order_acquire);
    uint32_t height = ctx.TargetHeight.load(std::memory_order_acquire);
    VkExtent3D extent = { std::max(width, 1u), std::max(height, 1u), 1 };


    ctx.FrameContexts.resize(frameCount);
    ctx.DepthImages.resize(frameCount);
    for (uint32_t i = 0; i < frameCount; i++) {

        VK_CHECK(vkCreateFence(dev.Device, &fenceInfo, nullptr, &ctx.FrameContexts[i].Fence));
        VK_CHECK(vkAllocateCommandBuffers(dev.Device, &allocInfo, &ctx.FrameContexts[i].CommandBuffer));


        ctx.DepthImages[i] = Renderer::AllocateDepthImage(dev, extent, VK_FORMAT_D32_SFLOAT);

    }

    // Register deletion entry for all depth images 
    // Register fences for deletion — command buffers are freed with the pool
    ctx.Deletions.PushFunction([&ctx, &dev]() { 
        for (uint32_t i = 0; i < ctx.FrameContexts.size(); i++) {
            if (ctx.FrameContexts[i].Fence != VK_NULL_HANDLE) { 
                vkDestroyFence(dev.Device, ctx.FrameContexts[i].Fence, nullptr); 
            }
        }

        for (uint32_t i = 0; i < ctx.DepthImages.size(); i++) {
            if (ctx.DepthImages[i].Image != VK_NULL_HANDLE) {
                Renderer::DeallocateImage(dev, ctx.DepthImages[i]);
            } 
        }
    });


}

void CreateTimelineSemaphore_(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev) {
    VkSemaphoreTypeCreateInfo typeInfo{ VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO };
    typeInfo.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
    typeInfo.initialValue  = 0;

    VkSemaphoreCreateInfo semInfo{ VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
    semInfo.pNext = &typeInfo;

    if (VK_OK(vkCreateSemaphore(dev.Device, &semInfo, nullptr, &ctx.TimelineSemaphore))) {
        VkSemaphore s = ctx.TimelineSemaphore;
        VkDevice    d = dev.Device;
        ctx.Deletions.PushFunction([d, s]() { vkDestroySemaphore(d, s, nullptr); });
    }
}

void CreateDescriptorPool_(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev) {
    // Game pool — general purpose
    VkDescriptorPoolSize gameSizes[] = {
        { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,         1000 },
        { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1000 },
        { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,         1000 },
    };
    VkDescriptorPoolCreateInfo gamePoolInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
    gamePoolInfo.flags         = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    gamePoolInfo.maxSets       = 1000;
    gamePoolInfo.poolSizeCount = static_cast<uint32_t>(std::size(gameSizes));
    gamePoolInfo.pPoolSizes    = gameSizes;

    if (VK_OK(vkCreateDescriptorPool(dev.Device, &gamePoolInfo, nullptr, &ctx.DescriptorPool))) {
        VkDescriptorPool p = ctx.DescriptorPool;
        VkDevice         d = dev.Device;
        ctx.Deletions.PushFunction([d, p]() { vkDestroyDescriptorPool(d, p, nullptr); });
    }
}

void CreateMeshPipeline_(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev)
{
    //Pipeline layout - 2 descriptor sets + push constants 
    VkDescriptorSetLayout setLayouts[] = {
        ctx.Bindless.Layout,       // set 0 - static (address table, samplers, textures)
        ctx.Bindless.FrameDataLayout  // set 1 - per frame (FrameData UBO)
    };

    VkPipelineLayoutCreateInfo pipelineLayoutInfo{ VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
    pipelineLayoutInfo.setLayoutCount         = 2;
    pipelineLayoutInfo.pSetLayouts            = setLayouts;
    pipelineLayoutInfo.pushConstantRangeCount = 0;
    pipelineLayoutInfo.pPushConstantRanges    = nullptr;


    if (VK_OK(vkCreatePipelineLayout(dev.Device, &pipelineLayoutInfo, nullptr, &ctx.MeshPipelineLayout))) {
        VkPipelineLayout l = ctx.MeshPipelineLayout;
        VkDevice         d = dev.Device;
        ctx.Deletions.PushFunction([d, l]() { vkDestroyPipelineLayout(d, l, nullptr); });
    }

    // --- Shaders ---
    VkShaderModule vertModule = Renderer::LoadShader(dev.Device, "shaders/mesh.vert", shaderc_glsl_vertex_shader);
    VkShaderModule fragModule = Renderer::LoadShader(dev.Device, "shaders/mesh.frag", shaderc_glsl_fragment_shader);

    VkPipelineShaderStageCreateInfo shaderStages[2] = {};
    shaderStages[0] = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO };
    shaderStages[0].stage  = VK_SHADER_STAGE_VERTEX_BIT;
    shaderStages[0].module = vertModule;
    shaderStages[0].pName  = "main";
    shaderStages[1] = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO };
    shaderStages[1].stage  = VK_SHADER_STAGE_FRAGMENT_BIT;
    shaderStages[1].module = fragModule;
    shaderStages[1].pName  = "main";

    // --- No vertex input - vertices fetched via buffer device address in shader ---
    VkPipelineVertexInputStateCreateInfo vertexInput{ VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
    vertexInput.vertexBindingDescriptionCount   = 0;
    vertexInput.pVertexBindingDescriptions      = nullptr;
    vertexInput.vertexAttributeDescriptionCount = 0;
    vertexInput.pVertexAttributeDescriptions    = nullptr;

    VkPipelineInputAssemblyStateCreateInfo inputAssembly{ VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO };
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineRasterizationStateCreateInfo rasterizer{ VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO };
    rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
    rasterizer.cullMode    = VK_CULL_MODE_BACK_BIT;
    rasterizer.frontFace   = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rasterizer.lineWidth   = 1.0f;

    VkPipelineMultisampleStateCreateInfo multisampling{ VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO };
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineColorBlendAttachmentState colorBlend{};
    colorBlend.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                                VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    colorBlend.blendEnable    = VK_FALSE;

    VkPipelineColorBlendStateCreateInfo blending{ VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO };
    blending.attachmentCount = 1;
    blending.pAttachments    = &colorBlend;

    VkPipelineDepthStencilStateCreateInfo depthStencil{ VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO };
    depthStencil.depthTestEnable  = VK_TRUE;
    depthStencil.depthWriteEnable = VK_TRUE;
    depthStencil.depthCompareOp   = VK_COMPARE_OP_LESS;

    VkDynamicState dynStates[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
    VkPipelineDynamicStateCreateInfo dynamicInfo{ VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO };
    dynamicInfo.dynamicStateCount = 2;
    dynamicInfo.pDynamicStates    = dynStates;

    VkPipelineViewportStateCreateInfo viewportState{ VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO };
    viewportState.viewportCount = 1;
    viewportState.scissorCount  = 1;

    VkFormat depthFormat = VK_FORMAT_D32_SFLOAT;
    VkPipelineRenderingCreateInfo renderingInfo{ VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO };
    renderingInfo.colorAttachmentCount    = 1;
    renderingInfo.pColorAttachmentFormats = &ctx.SwapchainImageFormat;
    renderingInfo.depthAttachmentFormat   = depthFormat;

    VkGraphicsPipelineCreateInfo pipelineInfo{ VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO };
    pipelineInfo.pNext               = &renderingInfo;
    pipelineInfo.stageCount          = 2;
    pipelineInfo.pStages             = shaderStages;
    pipelineInfo.pVertexInputState   = &vertexInput;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pViewportState      = &viewportState;
    pipelineInfo.pRasterizationState = &rasterizer;
    pipelineInfo.pMultisampleState   = &multisampling;
    pipelineInfo.pColorBlendState    = &blending;
    pipelineInfo.pDepthStencilState  = &depthStencil;
    pipelineInfo.pDynamicState       = &dynamicInfo;
    pipelineInfo.layout              = ctx.MeshPipelineLayout;

    if (VK_OK(vkCreateGraphicsPipelines(dev.Device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &ctx.MeshPipeline))) {
        VkPipeline p = ctx.MeshPipeline;
        VkDevice   d = dev.Device;
        ctx.Deletions.PushFunction([d, p]() { vkDestroyPipeline(d, p, nullptr); });
    }

    vkDestroyShaderModule(dev.Device, vertModule, nullptr);
    vkDestroyShaderModule(dev.Device, fragModule, nullptr);
}



// --- Bindless resources init ---

void CreateBindlessDescriptorPool_(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev)
{
    const uint32_t frameCount = ctx.FrameContextCount;

    VkDescriptorPoolSize poolSizes[] = {
        { VK_DESCRIPTOR_TYPE_SAMPLER,        Renderer::BindlessResource::MAX_SAMPLERS },
        { VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,  Renderer::BindlessResource::MAX_TEXTURES },
        { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, frameCount + 1                           },  // frameData UBOs + address table
    };

    VkDescriptorPoolCreateInfo poolInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
    poolInfo.flags         = VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT;
    poolInfo.maxSets       = 1 + frameCount;  // 1 static set + frameCount per-frame sets
    poolInfo.poolSizeCount = static_cast<uint32_t>(std::size(poolSizes));
    poolInfo.pPoolSizes    = poolSizes;

    if (VK_OK(vkCreateDescriptorPool(dev.Device, &poolInfo, nullptr, &ctx.Bindless.Pool)))
    {
        VkDescriptorPool p = ctx.Bindless.Pool;
        VkDevice         d = dev.Device;
        ctx.Deletions.PushFunction([d, p]() { vkDestroyDescriptorPool(d, p, nullptr); });
    }
}

void CreateBindlessDescriptorSetLayouts_(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev)
{
    // --- Static set layout (set 0) ---
    // Binding 0 - address table
    // Binding 1 - samplers
    // Binding 2 - textures
    VkDescriptorSetLayoutBinding staticBindings[3] = {};

    staticBindings[0].binding         = (uint32_t)Renderer::BindlessResource::StaticBindingSlot::AddressTable;
    staticBindings[0].descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    staticBindings[0].descriptorCount = 1;
    staticBindings[0].stageFlags      = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;

    staticBindings[1].binding         = (uint32_t)Renderer::BindlessResource::StaticBindingSlot::Samplers;
    staticBindings[1].descriptorType  = VK_DESCRIPTOR_TYPE_SAMPLER;
    staticBindings[1].descriptorCount = Renderer::BindlessResource::MAX_SAMPLERS;
    staticBindings[1].stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT;

    staticBindings[2].binding         = (uint32_t)Renderer::BindlessResource::StaticBindingSlot::Textures;
    staticBindings[2].descriptorType  = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
    staticBindings[2].descriptorCount = Renderer::BindlessResource::MAX_TEXTURES;
    staticBindings[2].stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorBindingFlags staticBindingFlags[3] = {
        0,
        0,
        VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT,
    };

    VkDescriptorSetLayoutBindingFlagsCreateInfo staticFlagsInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO };
    staticFlagsInfo.bindingCount  = 3;
    staticFlagsInfo.pBindingFlags = staticBindingFlags;

    VkDescriptorSetLayoutCreateInfo staticLayoutInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
    staticLayoutInfo.pNext        = &staticFlagsInfo;
    staticLayoutInfo.flags        = VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT;
    staticLayoutInfo.bindingCount = 3;
    staticLayoutInfo.pBindings    = staticBindings;

    if (VK_OK(vkCreateDescriptorSetLayout(dev.Device, &staticLayoutInfo, nullptr, &ctx.Bindless.Layout)))
    {
        VkDescriptorSetLayout l = ctx.Bindless.Layout;
        VkDevice              d = dev.Device;
        ctx.Deletions.PushFunction([d, l]() { vkDestroyDescriptorSetLayout(d, l, nullptr); });
    }

    // --- Per-frame set layout (set 1) ---
    // Binding 0 - FrameData UBO
    VkDescriptorSetLayoutBinding frameDataBinding{};
    frameDataBinding.binding         = (uint32_t)Renderer::BindlessResource::FrameBindingSlot::FrameData;
    frameDataBinding.descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    frameDataBinding.descriptorCount = 1;
    frameDataBinding.stageFlags      = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutCreateInfo frameDataLayoutInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
    frameDataLayoutInfo.bindingCount = 1;
    frameDataLayoutInfo.pBindings    = &frameDataBinding;

    if (VK_OK(vkCreateDescriptorSetLayout(dev.Device, &frameDataLayoutInfo, nullptr, &ctx.Bindless.FrameDataLayout)))
    {
        VkDescriptorSetLayout l = ctx.Bindless.FrameDataLayout;
        VkDevice              d = dev.Device;
        ctx.Deletions.PushFunction([d, l]() { vkDestroyDescriptorSetLayout(d, l, nullptr); });
    }
}

void AllocateBindlessDescriptorSets_(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev)
{
    const uint32_t frameCount = ctx.FrameContextCount;

    // Allocate static set
    VkDescriptorSetAllocateInfo staticAllocInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
    staticAllocInfo.descriptorPool     = ctx.Bindless.Pool;
    staticAllocInfo.descriptorSetCount = 1;
    staticAllocInfo.pSetLayouts        = &ctx.Bindless.Layout;
    VK_CHECK(vkAllocateDescriptorSets(dev.Device, &staticAllocInfo, &ctx.Bindless.Set));

    // Allocate per-frame sets
    ctx.Bindless.FrameDataSets.resize(frameCount);
    std::vector<VkDescriptorSetLayout> frameLayouts(frameCount, ctx.Bindless.FrameDataLayout);

    VkDescriptorSetAllocateInfo frameAllocInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
    frameAllocInfo.descriptorPool     = ctx.Bindless.Pool;
    frameAllocInfo.descriptorSetCount = frameCount;
    frameAllocInfo.pSetLayouts        = frameLayouts.data();
    VK_CHECK(vkAllocateDescriptorSets(dev.Device, &frameAllocInfo, ctx.Bindless.FrameDataSets.data()));
}

void CreateBindlessSamplers_(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev)
{
    auto CreateSampler = [&](SamplerType type, VkFilter filter, VkSamplerAddressMode addressMode,
        bool anisotropy = false, bool compare = false)
    {
        VkSamplerCreateInfo samplerInfo{ VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };
        samplerInfo.magFilter        = filter;
        samplerInfo.minFilter        = filter;
        samplerInfo.mipmapMode       = VK_SAMPLER_MIPMAP_MODE_LINEAR;
        samplerInfo.addressModeU     = addressMode;
        samplerInfo.addressModeV     = addressMode;
        samplerInfo.addressModeW     = addressMode;
        samplerInfo.anisotropyEnable = anisotropy ? VK_TRUE : VK_FALSE;
        samplerInfo.maxAnisotropy    = anisotropy ? 16.0f : 1.0f;
        samplerInfo.compareEnable    = compare ? VK_TRUE : VK_FALSE;
        samplerInfo.compareOp        = compare ? VK_COMPARE_OP_LESS_OR_EQUAL : VK_COMPARE_OP_NEVER;
        samplerInfo.borderColor      = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;
        samplerInfo.maxLod           = VK_LOD_CLAMP_NONE;

        VK_CHECK(vkCreateSampler(dev.Device, &samplerInfo, nullptr,
            &ctx.Bindless.Samplers[(uint32_t)type]));
    };

    CreateSampler(SamplerType::LinearRepeat,  VK_FILTER_LINEAR,  VK_SAMPLER_ADDRESS_MODE_REPEAT);
    CreateSampler(SamplerType::LinearClamp,   VK_FILTER_LINEAR,  VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE);
    CreateSampler(SamplerType::NearestRepeat, VK_FILTER_NEAREST, VK_SAMPLER_ADDRESS_MODE_REPEAT);
    CreateSampler(SamplerType::NearestClamp,  VK_FILTER_NEAREST, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE);
    CreateSampler(SamplerType::Anisotropic,   VK_FILTER_LINEAR,  VK_SAMPLER_ADDRESS_MODE_REPEAT,          true);
    CreateSampler(SamplerType::ShadowCompare, VK_FILTER_LINEAR,  VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER, false, true);
    CreateSampler(SamplerType::LinearBorder,  VK_FILTER_LINEAR,  VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER);
    ctx.Bindless.SamplerCount = (uint32_t)SamplerType::Count;

    ctx.Deletions.PushFunction([&ctx, &dev]() {
        for (uint32_t i = 0; i < ctx.Bindless.SamplerCount; i++)
            if (ctx.Bindless.Samplers[i] != VK_NULL_HANDLE)
                vkDestroySampler(dev.Device, ctx.Bindless.Samplers[i], nullptr);
    });
}

void AllocateBindlessBuffers_(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev)
{   
    LOG("AllocateBindlessBuffers_ start");
    using BR = Renderer::BindlessResource;   
    auto AllocateBuffer = [&](Renderer::AllocatedBuffer& buffer, VkDeviceSize size, VkBufferUsageFlags usage)
    {
        VmaAllocationCreateInfo vmaAllocInfo{};
        vmaAllocInfo.usage = VMA_MEMORY_USAGE_CPU_TO_GPU;
        vmaAllocInfo.flags = VMA_ALLOCATION_CREATE_MAPPED_BIT;

        VkBufferCreateInfo bufferInfo{ VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
        bufferInfo.size  = size;
        bufferInfo.usage = usage;


        LOG("Allocating");
        VmaAllocationInfo vmaInfo{};
        auto result = vmaCreateBuffer(dev.Allocator, &bufferInfo, &vmaAllocInfo,
            &buffer.Buffer, &buffer.Allocation, &vmaInfo);
        buffer.pMappedData = vmaInfo.pMappedData;
        buffer.Size        = size;    
        LOG("Allocating Done");

        if (result != VK_SUCCESS)
        {
            LOG("vmaCreateBuffer FAILED: {} bytes, result={}", size, (int)result);
            return;
        }
        ctx.Deletions.PushFunction([&buffer, &dev]() {
            vmaDestroyBuffer(dev.Allocator, buffer.Buffer, buffer.Allocation);
        });
    };


    const uint32_t frameCount = ctx.FrameContextCount;
    const uint32_t perFrameCount = (uint32_t)BR::PerFrameAddressSlot::Count;
    const uint32_t staticCount   = (uint32_t)BR::StaticAddressSlot::Count;
    const VkDeviceSize addressTableSize = sizeof(BR::PaddedAddress) * (frameCount * perFrameCount + staticCount);  

    AllocateBuffer(ctx.Bindless.AddressBuffer, addressTableSize, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT);


    ctx.Bindless.TransformBuffers.resize(frameCount);
    ctx.Bindless.MaterialBuffers.resize(frameCount);
    ctx.Bindless.FrameDataBuffers.resize(frameCount); 

    ctx.Bindless.RenderableObjectBuffers.resize(frameCount);
    ctx.Bindless.IndirectDrawBuffers.resize(frameCount);      

    ctx.Bindless.MainInstanceIDListBuffers.resize(frameCount);
    ctx.Bindless.PrePassInstanceIDListBuffers.resize(frameCount);
    ctx.Bindless.ShadowInstanceIDListBuffers.resize(frameCount);
    ctx.Bindless.TransparentInstanceIDListBuffers.resize(frameCount);  



    constexpr VkBufferUsageFlags kSSBOFlags =
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
        VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;  

    constexpr VkBufferUsageFlags kIndirectFlags =
        VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT |
        VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;

    constexpr VkBufferUsageFlags kInstanceIDListFlags =
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
        VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;

    glm::mat4 identity = glm::mat4(1.0f);

    for (uint32_t i = 0; i < frameCount; i++)
    {
        AllocateBuffer(ctx.Bindless.TransformBuffers[i],
            sizeof(glm::mat4) * BR::MAX_TRANSFORMS, kSSBOFlags);

        AllocateBuffer(ctx.Bindless.MaterialBuffers[i],
            BR::MAX_MATERIAL_BUFFER_MB * 1024 * 1024,
            kSSBOFlags);

        AllocateBuffer(ctx.Bindless.FrameDataBuffers[i],
            sizeof(Renderer::FrameData),
            VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT);

        memcpy((glm::mat4*)ctx.Bindless.TransformBuffers[i].pMappedData, &identity, sizeof(glm::mat4)); 

        AllocateBuffer(ctx.Bindless.RenderableObjectBuffers[i],
            sizeof(Renderer::RenderableObject) * BR::MAX_SCENE_OBJECTS, kSSBOFlags);

        AllocateBuffer(ctx.Bindless.IndirectDrawBuffers[i],
            sizeof(VkDrawIndexedIndirectCommand) * BR::MAX_DRAW_COMMANDS, kIndirectFlags); 

        // Ids for different render passes     
        AllocateBuffer(ctx.Bindless.MainInstanceIDListBuffers[i],
            sizeof(uint32_t) * BR::MAX_SCENE_OBJECTS, kInstanceIDListFlags); 

        AllocateBuffer(ctx.Bindless.PrePassInstanceIDListBuffers[i],
            sizeof(uint32_t) * BR::MAX_SCENE_OBJECTS, kInstanceIDListFlags);

        AllocateBuffer(ctx.Bindless.ShadowInstanceIDListBuffers[i],
            sizeof(uint32_t) * BR::MAX_SCENE_OBJECTS, kInstanceIDListFlags);

        AllocateBuffer(ctx.Bindless.TransparentInstanceIDListBuffers[i],
            sizeof(uint32_t) * BR::MAX_SCENE_OBJECTS, kInstanceIDListFlags);
    }                      

    LOG("AllocateBindlessBuffers_ end");
}

void BuildBindlessAddressTable_(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev)
{  
    LOG("BuildBindlessAddressTable_ start");
    using BR = Renderer::BindlessResource;
    const uint32_t frameCount    = ctx.FrameContextCount;
    BR::PaddedAddress* addressTable = (BR::PaddedAddress*)ctx.Bindless.AddressBuffer.pMappedData;
    auto PerFrame = [&](BR::PerFrameAddressSlot slot) -> BR::PaddedAddress* {
        return addressTable + (uint32_t)slot * frameCount;
    };
    auto Static = [&](BR::StaticAddressSlot slot) -> BR::PaddedAddress* {
        return addressTable + (uint32_t)BR::PerFrameAddressSlot::Count * frameCount + (uint32_t)slot;
    };
    VkBufferDeviceAddressInfo addrInfo{ VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO };   
    for (uint32_t i = 0; i < frameCount; i++)
    {
        addrInfo.buffer = ctx.Bindless.TransformBuffers[i].Buffer;
        PerFrame(BR::PerFrameAddressSlot::Transforms)[i].address = vkGetBufferDeviceAddress(dev.Device, &addrInfo);
        LOG("Frame {}: Transforms:        0x{:x}", i, PerFrame(BR::PerFrameAddressSlot::Transforms)[i].address);

        addrInfo.buffer = ctx.Bindless.MaterialBuffers[i].Buffer;
        PerFrame(BR::PerFrameAddressSlot::Materials)[i].address = vkGetBufferDeviceAddress(dev.Device, &addrInfo);
        LOG("Frame {}: Materials:         0x{:x}", i, PerFrame(BR::PerFrameAddressSlot::Materials)[i].address);

        addrInfo.buffer = ctx.Bindless.RenderableObjectBuffers[i].Buffer;
        PerFrame(BR::PerFrameAddressSlot::RenderableObjects)[i].address = vkGetBufferDeviceAddress(dev.Device, &addrInfo);
        LOG("Frame {}: RenderableObjects: 0x{:x}", i, PerFrame(BR::PerFrameAddressSlot::RenderableObjects)[i].address);

        addrInfo.buffer = ctx.Bindless.MainInstanceIDListBuffers[i].Buffer;
        PerFrame(BR::PerFrameAddressSlot::MainInstanceIDs)[i].address = vkGetBufferDeviceAddress(dev.Device, &addrInfo);
        LOG("Frame {}: MainInstanceIDs:   0x{:x}", i, PerFrame(BR::PerFrameAddressSlot::MainInstanceIDs)[i].address);

        addrInfo.buffer = ctx.Bindless.PrePassInstanceIDListBuffers[i].Buffer;
        PerFrame(BR::PerFrameAddressSlot::PrePassInstanceIDs)[i].address = vkGetBufferDeviceAddress(dev.Device, &addrInfo);
        LOG("Frame {}: PrePassInstanceIDs:0x{:x}", i, PerFrame(BR::PerFrameAddressSlot::PrePassInstanceIDs)[i].address);

        addrInfo.buffer = ctx.Bindless.ShadowInstanceIDListBuffers[i].Buffer;
        PerFrame(BR::PerFrameAddressSlot::ShadowInstanceIDs)[i].address = vkGetBufferDeviceAddress(dev.Device, &addrInfo);
        LOG("Frame {}: ShadowInstanceIDs: 0x{:x}", i, PerFrame(BR::PerFrameAddressSlot::ShadowInstanceIDs)[i].address);

        addrInfo.buffer = ctx.Bindless.TransparentInstanceIDListBuffers[i].Buffer;
        PerFrame(BR::PerFrameAddressSlot::TransparentInstanceIDs)[i].address = vkGetBufferDeviceAddress(dev.Device, &addrInfo);
        LOG("Frame {}: TransparentIDs:    0x{:x}", i, PerFrame(BR::PerFrameAddressSlot::TransparentInstanceIDs)[i].address);
    }

    addrInfo.buffer = ctx.GeometryVertexBuffer.Buffer;
    Static(BR::StaticAddressSlot::VertexBuffer)->address = vkGetBufferDeviceAddress(dev.Device, &addrInfo);
    LOG("VertexBuffer address:  0x{:x}", Static(BR::StaticAddressSlot::VertexBuffer)->address);

    addrInfo.buffer = ctx.GeometryIndexBuffer.Buffer;
    Static(BR::StaticAddressSlot::IndexBuffer)->address = vkGetBufferDeviceAddress(dev.Device, &addrInfo);
    LOG("IndexBuffer address:   0x{:x}", Static(BR::StaticAddressSlot::IndexBuffer)->address);
    
    LOG("BuildBindlessAddressTable_ end");
}


void WriteBindlessDescriptorSets_(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev)
{
    const uint32_t frameCount = ctx.FrameContextCount;

    // --- Write static set ---
    VkDescriptorBufferInfo addrBufInfo{};
    addrBufInfo.buffer = ctx.Bindless.AddressBuffer.Buffer;
    addrBufInfo.offset = 0;
    addrBufInfo.range  = VK_WHOLE_SIZE;

    VkDescriptorImageInfo samplerInfos[Renderer::BindlessResource::MAX_SAMPLERS] = {};
    for (uint32_t i = 0; i < ctx.Bindless.SamplerCount; i++)
        samplerInfos[i].sampler = ctx.Bindless.Samplers[i];

    VkWriteDescriptorSet staticWrites[2] = {};

    staticWrites[0].sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    staticWrites[0].dstSet          = ctx.Bindless.Set;
    staticWrites[0].dstBinding      = (uint32_t)Renderer::BindlessResource::StaticBindingSlot::AddressTable;
    staticWrites[0].descriptorCount = 1;
    staticWrites[0].descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    staticWrites[0].pBufferInfo     = &addrBufInfo;

    staticWrites[1].sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    staticWrites[1].dstSet          = ctx.Bindless.Set;
    staticWrites[1].dstBinding      = (uint32_t)Renderer::BindlessResource::StaticBindingSlot::Samplers;
    staticWrites[1].descriptorCount = ctx.Bindless.SamplerCount;
    staticWrites[1].descriptorType  = VK_DESCRIPTOR_TYPE_SAMPLER;
    staticWrites[1].pImageInfo      = samplerInfos;

    vkUpdateDescriptorSets(dev.Device, 2, staticWrites, 0, nullptr);

    // --- Write per-frame sets ---
    for (uint32_t i = 0; i < frameCount; i++)
    {
        VkDescriptorBufferInfo frameDataInfo{};
        frameDataInfo.buffer = ctx.Bindless.FrameDataBuffers[i].Buffer;
        frameDataInfo.offset = 0;
        frameDataInfo.range  = VK_WHOLE_SIZE;

        VkWriteDescriptorSet frameWrite{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
        frameWrite.dstSet          = ctx.Bindless.FrameDataSets[i];
        frameWrite.dstBinding      = (uint32_t)Renderer::BindlessResource::FrameBindingSlot::FrameData;
        frameWrite.descriptorCount = 1;
        frameWrite.descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        frameWrite.pBufferInfo     = &frameDataInfo;

        vkUpdateDescriptorSets(dev.Device, 1, &frameWrite, 0, nullptr);
    }
}

void CreateBindlessPipelineLayout_(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev)
{
    VkDescriptorSetLayout setLayouts[] = {
        ctx.Bindless.Layout,
        ctx.Bindless.FrameDataLayout
    };

    VkPipelineLayoutCreateInfo layoutInfo{ VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
    layoutInfo.setLayoutCount         = 2;
    layoutInfo.pSetLayouts            = setLayouts;
    layoutInfo.pushConstantRangeCount = 0;
    layoutInfo.pPushConstantRanges    = nullptr;

    if (VK_OK(vkCreatePipelineLayout(dev.Device, &layoutInfo, nullptr, &ctx.Bindless.PipelineLayout))) {
        VkPipelineLayout l = ctx.Bindless.PipelineLayout;
        VkDevice         d = dev.Device;
        ctx.Deletions.PushFunction([d, l]() { vkDestroyPipelineLayout(d, l, nullptr); });
    }
}

void CreateBindlessResources_(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev)
{
    CreateBindlessDescriptorPool_       (ctx, dev);
    CreateBindlessDescriptorSetLayouts_ (ctx, dev);
    AllocateBindlessDescriptorSets_     (ctx, dev);
    CreateBindlessSamplers_             (ctx, dev);
    AllocateBindlessBuffers_            (ctx, dev);
    BuildBindlessAddressTable_          (ctx, dev);
    WriteBindlessDescriptorSets_        (ctx, dev); 
    CreateBindlessPipelineLayout_       (ctx, dev); 
}


void AllocateGeometryBuffers_(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev)
{
    auto AllocateGPUBuffer = [&](Renderer::AllocatedBuffer& buffer, VkDeviceSize size, VkBufferUsageFlags usage)
    {
        VmaAllocationCreateInfo vmaAllocInfo{};
        vmaAllocInfo.usage = VMA_MEMORY_USAGE_GPU_ONLY;

        VkBufferCreateInfo bufferInfo{ VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
        bufferInfo.size  = size;
        bufferInfo.usage = usage;

        vmaCreateBuffer(dev.Allocator, &bufferInfo, &vmaAllocInfo,
            &buffer.Buffer, &buffer.Allocation, nullptr);
        buffer.Size = size;

        ctx.Deletions.PushFunction([&buffer, &dev]() {
            vmaDestroyBuffer(dev.Allocator, buffer.Buffer, buffer.Allocation);
        });
    };

    constexpr VkBufferUsageFlags kVertexFlags =
        VK_BUFFER_USAGE_VERTEX_BUFFER_BIT   |
        VK_BUFFER_USAGE_TRANSFER_DST_BIT    |
        VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    
    constexpr VkBufferUsageFlags kIndexFlags =
        VK_BUFFER_USAGE_INDEX_BUFFER_BIT    |
        VK_BUFFER_USAGE_TRANSFER_DST_BIT    |
        VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    
    AllocateGPUBuffer(ctx.GeometryVertexBuffer, ctx.GeometryVertexAllocator.Capacity(), kVertexFlags);
    AllocateGPUBuffer(ctx.GeometryIndexBuffer,  ctx.GeometryIndexAllocator.Capacity(),  kIndexFlags);
}


// ------

void FreeDescriptorSet_(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev, VkDescriptorSet& set) {
    if (set == VK_NULL_HANDLE || ctx.DescriptorPool == VK_NULL_HANDLE) return;
    vkFreeDescriptorSets(dev.Device, ctx.DescriptorPool, 1, &set);
    set = VK_NULL_HANDLE;
}


void FreeGeometryAndTextures_(Renderer::RenderContext& renderCtx, Renderer::DeviceContext& devCtx)
{
    // Drain any unprocessed geometry commands
    GeometryPacket geoPacket;
    while (renderCtx.Geometry.GetNextCommandPacket(geoPacket)) {
        for (auto& cmd : geoPacket.Commands) {
            if (std::holds_alternative<GeometryCommands::Ready>(cmd)) {
                auto& task = std::get<GeometryCommands::Ready>(cmd);
                for (auto& res : task.Pending->Resources.Geometry) {
                    //DeallocateBuffer(devCtx, res.VertexBuffer);
                    //DeallocateBuffer(devCtx, res.IndexBuffer);
                }
            }
        }
    }

    // Drain any unprocessed texture commands
    TexturePacket texPacket;
    while (renderCtx.Textures.GetNextCommandPacket(texPacket)) {
        for (auto& cmd : texPacket.Commands) {
            if (std::holds_alternative<TextureCommands::Ready>(cmd)) {
                auto& task = std::get<TextureCommands::Ready>(cmd);
                for (auto& res : task.Pending->Resources.Textures) {
                    if (res.GPUImage.Image != VK_NULL_HANDLE) {
                        DeallocateImage(devCtx, res.GPUImage);
                    }
                }
            }
        }
    }

    // Free all geometry (Bindless geometry now)
    for (uint32_t i = 0; i < renderCtx.Geometry.Size(); i++)
    {
        // if (!renderCtx.Geometry.Exists(i)) continue;
        // GeometryResource& res = renderCtx.Geometry.Get(i);
        // if (res.VertexBuffer.Buffer != VK_NULL_HANDLE)
        //     DeallocateBuffer(devCtx, res.VertexBuffer);
        // if (res.IndexBuffer.Buffer != VK_NULL_HANDLE)
        //     DeallocateBuffer(devCtx, res.IndexBuffer);
    }

    // Free all textures
    for (uint32_t i = 0; i < renderCtx.Textures.Size(); i++)
    {
        if (!renderCtx.Textures.Exists(i)) continue;
        TextureResource& res = renderCtx.Textures.Get(i);
        if (res.DescriptorSet != VK_NULL_HANDLE)
            FreeDescriptorSet_(renderCtx, devCtx, res.DescriptorSet);
        if (res.GPUImage.Image != VK_NULL_HANDLE)
            DeallocateImage(devCtx, res.GPUImage);
    }
}


} // anonymous namespace


namespace Renderer { namespace Render {
// ---------------------------------------------------------------------------
// Public API - Init / Destroy
// ---------------------------------------------------------------------------

void InitContext(RenderContext& ctx, DeviceContext& dev, VkFormat swapchainFormat) {
    ctx.Queue = dev.RenderQueue;   
    
    Renderer::InitImmediateContext(ctx.Immediate, dev, dev.RenderQueue, dev.QueueFamilies.GraphicsFamily.value());
        ctx.Deletions.PushFunction([&ctx, &dev]() {
        Renderer::DestroyImmediateContext(ctx.Immediate, dev);
    });


    ctx.SwapchainImageFormat = swapchainFormat;

    CreateCommandInfrastructure_(ctx, dev);
    CreateFrameSlots_(ctx, dev);
    CreateTimelineSemaphore_(ctx, dev);
    CreateDescriptorPool_(ctx, dev);    


    AllocateGeometryBuffers_(ctx, dev);
    
    CreateBindlessResources_(ctx, dev);    

    // must go after create bindless
    //CreateMeshPipeline_(ctx, dev); 

    BuildAllPipelines(ctx, dev);
    // destroy all pipelines on shutdown
}

void DestroyContext(RenderContext& ctx, DeviceContext& dev) { 
    LOG("DestroyContext Render"); 
    // destroy all pipelines on shutdown
    for (auto& pipeline : ctx.Pipelines) {if (pipeline.Handle != 0) {
            vkDestroyPipeline(dev.Device, (VkPipeline)pipeline.Handle, nullptr);
        }
    }
    FreeGeometryAndTextures_(ctx,dev);  
    ctx.Deletions.Flush();  
}  




void ProcessGeometryCommand(RenderContext& renderCtx, UploadContext& uploadCtx,  DeviceContext& devCtx, GeometryCommand& cmd)
{
    if (std::holds_alternative<GeometryCommands::Ready>(cmd))
    {
        auto& task = std::get<GeometryCommands::Ready>(cmd);
        auto& span = task.Pending->Info.GeometrySpan;

        // Memcopy resources into the reserved span
        for (uint32_t i = 0; i < span.Count; i++) { 
            renderCtx.Geometry.Get(span.Start + i) = std::move(task.Pending->Resources.Geometry[i]); 
            renderCtx.Geometry.Get(span.Start + i).Ready = true;
        }
            

        // Signal that geometry is done
        task.Pending->DecrementPending();

        LOG("[Render] Geometry ready at span [{}, {}]", span.Start, span.Count);
    }
    else if (std::holds_alternative<GeometryCommands::Destroy>(cmd))
    {
        auto& task = std::get<GeometryCommands::Destroy>(cmd);
        auto& span = task.Pending->Info.GeometrySpan;
        for (uint32_t i = 0; i < span.Count; i++)
        {
            GeometryResource& res = renderCtx.Geometry.Get(span.Start + i);
            uploadCtx.GeometryFreeQueue.push(res);
            res = {};
        }
        renderCtx.Geometry.AddRecycle(span);
        LOG("[Render] Geometry destroyed at span [{}, {}]", span.Start, span.Count);
    }
}

void ProcessGeometryCommands(RenderContext& renderCtx, UploadContext& uploadCtx,  DeviceContext& devCtx)
{
    GeometryPacket packet;
    while (renderCtx.Geometry.GetNextCommandPacket(packet))
        for (auto& cmd : packet.Commands)
            ProcessGeometryCommand(renderCtx, uploadCtx, devCtx, cmd);
}

void ProcessTextureCommand(RenderContext& renderCtx, DeviceContext& devCtx, TextureCommand& cmd)
{
    if (std::holds_alternative<TextureCommands::Ready>(cmd))
    {
        auto& task = std::get<TextureCommands::Ready>(cmd);
        auto& span = task.Pending->Info.TextureSpan;

        for (uint32_t i = 0; i < span.Count; i++)
        {
            renderCtx.Textures.Get(span.Start + i) = std::move(task.Pending->Resources.Textures[i]);
            RegisterTexture(renderCtx, devCtx, span.Start + i);
            renderCtx.Textures.Get(span.Start + i).Ready = true;
        }
       // Signal that texture is done
        task.Pending->DecrementPending();

        LOG("[Render] Textures ready at span [{}, {}]", span.Start, span.Count);
    }
    else if (std::holds_alternative<TextureCommands::Destroy>(cmd))
    {
        auto& task = std::get<TextureCommands::Destroy>(cmd);
        auto& span = task.Pending->Info.TextureSpan;

        for (uint32_t i = 0; i < span.Count; i++)
        {
            TextureResource& res = renderCtx.Textures.Get(span.Start + i);
            if (res.DescriptorSet != VK_NULL_HANDLE)
                FreeDescriptorSet_(renderCtx, devCtx, res.DescriptorSet);
            if (res.GPUImage.Image != VK_NULL_HANDLE)
                DeallocateImage(devCtx, res.GPUImage);
            res = {};
        }

        renderCtx.Textures.AddRecycle(span);
        LOG("[Render] Textures destroyed at span [{}, {}]", span.Start, span.Count);
    }
}

void ProcessTextureCommands(RenderContext& renderCtx, DeviceContext& devCtx)
{
    TexturePacket packet;
    while (renderCtx.Textures.GetNextCommandPacket(packet))
        for (auto& cmd : packet.Commands)
            ProcessTextureCommand(renderCtx, devCtx, cmd);
}


void ProcessSkinCommand(RenderContext& renderCtx, DeviceContext& devCtx, SkinCommand& cmd)
{
    if (std::holds_alternative<SkinCommands::Ready>(cmd))
    {
        auto& task = std::get<SkinCommands::Ready>(cmd);
        auto& span = task.Pending->Info.SkinSpan;

        for (uint32_t i = 0; i < span.Count; i++)
            renderCtx.Skins.Get(span.Start + i) = std::move(task.Pending->Resources.Skins[i]);

        task.Pending->DecrementPending();
    }
    else if (std::holds_alternative<SkinCommands::Destroy>(cmd))
    {
        auto& task = std::get<SkinCommands::Destroy>(cmd);
        auto& span = task.Pending->Info.SkinSpan;

        for (uint32_t i = 0; i < span.Count; i++)
        {
            SkinResource& res = renderCtx.Skins.Get(span.Start + i);
            DeallocateBuffer(devCtx, res.Buffer);
            res = {};
        }

        renderCtx.Skins.AddRecycle(span);
    }
}

void ProcessSkinCommands(RenderContext& renderCtx, DeviceContext& devCtx)
{
    SkinPacket packet;
    while (renderCtx.Skins.GetNextCommandPacket(packet))
        for (auto& cmd : packet.Commands)
            ProcessSkinCommand(renderCtx, devCtx, cmd);
}




void RegisterTexture(RenderContext& ctx, DeviceContext& dev, size_t index)
{
    TextureResource& tex = ctx.Textures.Get(index);

    VkDescriptorImageInfo imageInfo{};
    imageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    imageInfo.imageView   = tex.GPUImage.ImageView;

    VkWriteDescriptorSet write{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
    write.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write.dstSet          = ctx.Bindless.Set;
    write.dstBinding      = (uint32_t)Renderer::BindlessResource::StaticBindingSlot::Textures;
    write.dstArrayElement = (uint32_t)index;
    write.descriptorCount = 1;
    write.descriptorType  = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
    write.pImageInfo      = &imageInfo;

    vkUpdateDescriptorSets(dev.Device, 1, &write, 0, nullptr);
    LOG("RegisterTexture at index {}", index);
}











void ResizeRenderedFrame(RenderContext& ctx, PresentContext& present,
    DeviceContext& dev, RenderedFrameData* renderedFrame, AllocatedImage* depthImage)
{
    uint32_t width  = ctx.TargetWidth.load(std::memory_order_acquire);
    uint32_t height = ctx.TargetHeight.load(std::memory_order_acquire);
    if (width == 0 || height == 0) return;

    VkExtent3D extent = { width, height, 1 };

    // Resize color image if needed
    bool colorNeedsResize = renderedFrame->Frame.Extent.width  != width ||
                            renderedFrame->Frame.Extent.height != height;
    if (colorNeedsResize) { 

        std::vector<VkSemaphore> waitSems   = { ctx.TimelineSemaphore,       renderedFrame->PresentDoneTimeline };
        std::vector<uint64_t>    waitValues = { renderedFrame->FrameSyncID,   renderedFrame->PresentDoneSyncID   };

        VkSemaphoreWaitInfo waitInfo{ VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO };
        waitInfo.semaphoreCount = (uint32_t)waitSems.size();
        waitInfo.pSemaphores    = waitSems.data();
        waitInfo.pValues        = waitValues.data();
        vkWaitSemaphores(dev.Device, &waitInfo, UINT64_MAX);



        VkFormat format = renderedFrame->Frame.Format;
        DeallocateImage(dev, renderedFrame->Frame);
        VkImageUsageFlags usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
                                  VK_IMAGE_USAGE_SAMPLED_BIT          |
                                  VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
        renderedFrame->Frame = AllocateImage(dev, extent, format, usage);

        // Update present thread descriptor set
        VkDescriptorImageInfo imageInfo{};
        imageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        imageInfo.imageView   = renderedFrame->Frame.ImageView;
        imageInfo.sampler     = present.Sampler;
        VkWriteDescriptorSet write{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
        write.dstSet          = renderedFrame->WarpDescriptorSet;
        write.dstBinding      = 0;
        write.descriptorCount = 1;
        write.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        write.pImageInfo      = &imageInfo;
        vkUpdateDescriptorSets(dev.Device, 1, &write, 0, nullptr);
    }

    // Resize depth image independently
    bool depthNeedsResize = depthImage->Extent.width  != width ||
                            depthImage->Extent.height != height;
    if (depthNeedsResize) {    
        DeallocateImage(dev, *depthImage);
        *depthImage = AllocateDepthImage(dev, extent, VK_FORMAT_D32_SFLOAT);
    }
}





//  void RenderSceneBatches(RenderContext& ctx, DeviceContext& dev,
//                          SceneData* data, FrameContext* frame,
//                          RenderedFrameData* renderedFrame,
//                          uint32_t frameContextIndex)
//  {
//      if (!data || data->Batches.Data.empty()) return;
//  
//      vkCmdBindIndexBuffer(frame->CommandBuffer, 
//          ctx.GeometryIndexBuffer.Buffer, 0, VK_INDEX_TYPE_UINT32);
//  
//      vkCmdBindDescriptorSets(frame->CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
//          ctx.Bindless.PipelineLayout, 0, 1, &ctx.Bindless.Set, 0, nullptr);
//  
//      vkCmdBindDescriptorSets(frame->CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
//          ctx.Bindless.PipelineLayout, 1, 1, &ctx.Bindless.FrameDataSets[frameContextIndex], 0, nullptr);
//  
//      VkViewport viewport{};
//      viewport.x        = 0.0f;
//      viewport.y        = (float)renderedFrame->Frame.Extent.height;
//      viewport.width    = (float)renderedFrame->Frame.Extent.width;
//      viewport.height   = -(float)renderedFrame->Frame.Extent.height;
//      viewport.minDepth = 0.0f;
//      viewport.maxDepth = 1.0f;
//      vkCmdSetViewport(frame->CommandBuffer, 0, 1, &viewport);
//  
//      VkRect2D scissor{ {0, 0}, { renderedFrame->Frame.Extent.width, renderedFrame->Frame.Extent.height } };
//      vkCmdSetScissor(frame->CommandBuffer, 0, 1, &scissor);
//  
//      RenderableObject* ssbo = (RenderableObject*)ctx.Bindless.RenderableObjectBuffers[frameContextIndex].pMappedData;
//      VkDrawIndexedIndirectCommand* indirect = (VkDrawIndexedIndirectCommand*)ctx.Bindless.IndirectDrawBuffers[frameContextIndex].pMappedData;
//  
//      uint32_t instanceOffset = 0;
//      uint32_t commandOffset  = 0;
//                                                                                      
//      for (uint32_t pipelineID = 0; pipelineID < data->Batches.PipelineCount(); pipelineID++)
//      {
//          uint32_t pipelineCommandStart = commandOffset;
//  
//          for (uint32_t geoID = 0; geoID < data->Batches.GeometryCount(pipelineID); geoID++)
//          {
//              auto& instances = data->Batches.Get(pipelineID, geoID);
//              if (instances.empty()){ /*LOG("Geo {} - does not exist", geoID); */ continue; }
//  
//              GeometryResource& geo = ctx.Geometry.Get(geoID);
//              if (!geo.Ready) { LOG("Geo {} - not ready", geoID); continue; }  
//  
//              //LOG("Geo {} - {} instances, IndexCount: {}, IndexByteOffset: {}, VertexByteOffset: {}", 
//              //geoID, instances.size(), geo.IndexCount, geo.IndexByteOffset, geo.VertexByteOffset);
//  
//              indirect[commandOffset].indexCount    = geo.IndexCount;
//              indirect[commandOffset].instanceCount = static_cast<uint32_t>(instances.size());
//              indirect[commandOffset].firstIndex    = geo.IndexByteOffset / sizeof(uint32_t);
//              indirect[commandOffset].vertexOffset  = 0;
//              indirect[commandOffset].firstInstance = instanceOffset;
//              commandOffset++;
//  
//              for (auto& obj : instances)
//              {   
//               
//                  ssbo[instanceOffset].VertexByteOffset   = geo.VertexByteOffset;
//                  ssbo[instanceOffset].MaterialByteOffset = obj.MaterialByteOffset;
//                  ssbo[instanceOffset].TransformID        = obj.TransformID;
//                  ssbo[instanceOffset].SkinAddress        = 0;
//                  ssbo[instanceOffset].BoneCount          = 0;
//  
//                  if (ctx.Skins.Exists(obj.SkinID))
//                  {
//                      SkinResource& skin = ctx.Skins.Get(obj.SkinID);
//                      if (skin.Ready)
//                      {
//                          ssbo[instanceOffset].SkinAddress = skin.Address;
//                          ssbo[instanceOffset].BoneCount   = skin.JointCount;
//                      }
//                  }
//                  instanceOffset++;
//              }
//          }
//  
//  
//          //LOG("SSBO[0]: VertexByteOffset={}, MaterialID={}, TransformID={}", 
//          //    ssbo[0].VertexByteOffset, ssbo[0].MaterialID, ssbo[0].TransformID);
//          //LOG("Indirect[0]: indexCount={}, instanceCount={}, firstIndex={}, firstInstance={}",
//          //    indirect[0].indexCount, indirect[0].instanceCount, 
//          //    indirect[0].firstIndex, indirect[0].firstInstance);
//          vkCmdBindPipeline(frame->CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, (VkPipeline)ctx.Pipelines[pipelineID].Handle);
//          vkCmdDrawIndexedIndirect(frame->CommandBuffer,
//              ctx.Bindless.IndirectDrawBuffers[frameContextIndex].Buffer,
//              pipelineCommandStart * sizeof(VkDrawIndexedIndirectCommand),
//              commandOffset - pipelineCommandStart,
//              sizeof(VkDrawIndexedIndirectCommand));
//      }
//  } 


void Begin(RenderContext& ctx, DeviceContext& dev,
           SceneData* data, FrameContext* frame,
           RenderedFrameData* renderedFrame, AllocatedImage* depthImage,
           uint32_t frameContextIndex)
{
    vkResetFences(dev.Device, 1, &frame->Fence);
    vkResetCommandBuffer(frame->CommandBuffer, 0);

    VkCommandBufferBeginInfo beginInfo{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(frame->CommandBuffer, &beginInfo);

    if (data)
    {
        // --- FrameData UBO ---
        FrameData* frameData = (FrameData*)ctx.Bindless.FrameDataBuffers[frameContextIndex].pMappedData;
        frameData->ViewMatrix           = data->ViewMatrix;
        frameData->ProjectionMatrix     = data->ProjectionMatrix;
        frameData->ViewProjectionMatrix = data->ProjectionMatrix * data->ViewMatrix;
        frameData->CameraPosition       = glm::vec4(data->CameraPos, 0.f);
        frameData->LightPosition        = glm::vec4(2.0f, 10.f, 2.f, 0.f);
        frameData->LightColor           = glm::vec4(1.0f);
        frameData->FrameContextIndex    = frameContextIndex;
        frameData->DeltaTime            = data->DeltaTime;
        frameData->TotalTime            = (float)data->TotalTime;
        frameData->_pad                 = 0;

        // --- Dirty transforms ---
        glm::mat4* transformBuffer = (glm::mat4*)ctx.Bindless.TransformBuffers[frameContextIndex].pMappedData;
        for (auto& dirty : data->DirtyTransforms)
            transformBuffer[dirty.InstanceID] = dirty.Transform;

        // --- Dirty materials ---
        //  uint8_t* materialBuffer = (uint8_t*)ctx.Bindless.MaterialBuffers[frameContextIndex].pMappedData;
        //  or (auto& dirty : data->DirtyMaterials)
        //     std::visit([&](auto& mat) {
        //         memcpy(materialBuffer + dirty.InstanceByteOffset, &mat, sizeof(mat));
        //     }, dirty.Data);       

        uint8_t* materialBuffer = (uint8_t*)ctx.Bindless.MaterialBuffers[frameContextIndex].pMappedData;
        for (auto& dirty : data->DirtyMaterials)
            dirty.Data.Visit([&](auto& mat) {
                memcpy(materialBuffer + dirty.InstanceByteOffset, &mat, sizeof(mat));
            });


       
        // --- SSBO — written once, shared across all passes ---
        RenderableObject* ssbo = (RenderableObject*)ctx.Bindless.RenderableObjectBuffers[frameContextIndex].pMappedData;
        for (uint32_t i = 0; i < data->Batches.Objects.size(); i++)
        {
            const SceneObject& obj = data->Batches.Objects[i];
            //LOG("Object {}: MaterialByteOffset={}, TransformID={}, GeometryID={}", i, obj.MaterialByteOffset, obj.TransformID, obj.GeometryID);
            GeometryResource&  geo     = ctx.Geometry.Get(obj.GeometryID);
            ssbo[i].VertexByteOffset   = geo.VertexByteOffset;
            ssbo[i].MaterialByteOffset = obj.MaterialByteOffset;
            ssbo[i].TransformID        = obj.TransformID;
            ssbo[i].SkinAddress        = 0;
            ssbo[i].BoneCount          = 0;
            if (ctx.Skins.Exists(obj.SkinID))
            {
                SkinResource& skin = ctx.Skins.Get(obj.SkinID);
                if (skin.Ready)
                {
                    ssbo[i].SkinAddress = skin.Address;
                    ssbo[i].BoneCount   = skin.JointCount;
                }
            }
        } 

        // once all the data is on the gpu, mark the slot to clear dirty transforms/materials on the app thread when it returns.
        data->LastFrameContextBit = (1 << frameContextIndex);  


        // --- Write instance ID lists and indirect commands ---
        uint32_t* mainInstanceIDs = (uint32_t*)ctx.Bindless.MainInstanceIDListBuffers[frameContextIndex].pMappedData;
        VkDrawIndexedIndirectCommand* indirect = (VkDrawIndexedIndirectCommand*)ctx.Bindless.IndirectDrawBuffers[frameContextIndex].pMappedData;

        uint32_t instanceIDOffset = 0;
        uint32_t commandOffset    = 0;

        // --- Main pass ---
        RenderPassBatch& mainPass = data->Batches.MainPass;
        mainPass.Commands.resize(mainPass.PipelineCount(), { 0, 0 });

        for (uint32_t p = 0; p < mainPass.PipelineCount(); p++)
        {
            uint32_t pipelineCommandStart = commandOffset;

            for (uint32_t g = 0; g < mainPass.GeoCount(p); g++)
            {
                const auto& indices = mainPass.Get(p, g);
                if (indices.empty()) continue;

                uint32_t sparseGeoID  = mainPass.GetGeoID(p, g);
                GeometryResource& geo = ctx.Geometry.Get(sparseGeoID);
                if (!geo.Ready) continue;

                uint32_t batchStart = instanceIDOffset;
                for (uint32_t idx : indices)
                    mainInstanceIDs[instanceIDOffset++] = idx;

                indirect[commandOffset].indexCount    = geo.IndexCount;
                indirect[commandOffset].instanceCount = (uint32_t)indices.size();
                indirect[commandOffset].firstIndex    = geo.IndexByteOffset / sizeof(uint32_t);
                indirect[commandOffset].vertexOffset  = 0;
                indirect[commandOffset].firstInstance = batchStart;
                commandOffset++;
            }

            mainPass.Commands[p] = { pipelineCommandStart, commandOffset - pipelineCommandStart };
        }

        // Shadow pass and other passes would continue here using commandOffset
    }

    // --- Memory barrier — ensure all CPU writes are visible to shaders ---
    VkMemoryBarrier barrier{ VK_STRUCTURE_TYPE_MEMORY_BARRIER };
    barrier.srcAccessMask = VK_ACCESS_HOST_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    vkCmdPipelineBarrier(frame->CommandBuffer,
        VK_PIPELINE_STAGE_HOST_BIT,
        VK_PIPELINE_STAGE_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
        0, 1, &barrier, 0, nullptr, 0, nullptr);

    // --- Image transitions ---
    Renderer::TransitionImageLayout(frame->CommandBuffer, renderedFrame->Frame.Image,
        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    Renderer::TransitionImageLayout(frame->CommandBuffer, depthImage->Image,
        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);

    VkRenderingAttachmentInfo colorAttachment{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
    colorAttachment.imageView   = renderedFrame->Frame.ImageView;
    colorAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colorAttachment.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colorAttachment.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    colorAttachment.clearValue  = { 0.1f, 0.1f, 0.2f, 1.0f };

    VkRenderingAttachmentInfo depthAttachment{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
    depthAttachment.imageView   = depthImage->ImageView;
    depthAttachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    depthAttachment.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depthAttachment.storeOp     = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depthAttachment.clearValue.depthStencil = { 1.0f, 0 };

    VkRenderingInfo renderInfo{ VK_STRUCTURE_TYPE_RENDERING_INFO };
    renderInfo.renderArea           = { {0, 0}, { renderedFrame->Frame.Extent.width, renderedFrame->Frame.Extent.height } };
    renderInfo.layerCount           = 1;
    renderInfo.colorAttachmentCount = 1;
    renderInfo.pColorAttachments    = &colorAttachment;
    renderInfo.pDepthAttachment     = &depthAttachment;

    VkRect2D scissor{ {0, 0}, { renderedFrame->Frame.Extent.width, renderedFrame->Frame.Extent.height } };
    vkCmdSetScissor(frame->CommandBuffer, 0, 1, &scissor);

    vkCmdBeginRendering(frame->CommandBuffer, &renderInfo);
}


void RenderSceneBatches(RenderContext& ctx, DeviceContext& dev,
                        SceneData* data, FrameContext* frame,
                        RenderedFrameData* renderedFrame,
                        uint32_t frameContextIndex)
{
    if (!data || data->Batches.Objects.empty()) return;

    vkCmdBindIndexBuffer(frame->CommandBuffer,
        ctx.GeometryIndexBuffer.Buffer, 0, VK_INDEX_TYPE_UINT32);

    vkCmdBindDescriptorSets(frame->CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
        ctx.Bindless.PipelineLayout, 0, 1, &ctx.Bindless.Set, 0, nullptr);

    vkCmdBindDescriptorSets(frame->CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
        ctx.Bindless.PipelineLayout, 1, 1, &ctx.Bindless.FrameDataSets[frameContextIndex], 0, nullptr);

    VkViewport viewport{};
    viewport.x        = 0.0f;
    viewport.y        = (float)renderedFrame->Frame.Extent.height;
    viewport.width    = (float)renderedFrame->Frame.Extent.width;
    viewport.height   = -(float)renderedFrame->Frame.Extent.height;
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(frame->CommandBuffer, 0, 1, &viewport);

    VkRect2D scissor{ {0, 0}, { renderedFrame->Frame.Extent.width, renderedFrame->Frame.Extent.height } };
    vkCmdSetScissor(frame->CommandBuffer, 0, 1, &scissor);

    const RenderPassBatch& mainPass = data->Batches.MainPass;

    for (uint32_t p = 0; p < mainPass.PipelineCount(); p++)
    {
        const auto& cmd = mainPass.Commands[p];
        if (cmd.Count == 0) continue;

        uint32_t sparsePipelineID = mainPass.GetPipelineID(p);
        vkCmdBindPipeline(frame->CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
            (VkPipeline)ctx.Pipelines[sparsePipelineID].Handle);

        vkCmdDrawIndexedIndirect(frame->CommandBuffer,
            ctx.Bindless.IndirectDrawBuffers[frameContextIndex].Buffer,
            cmd.Start * sizeof(VkDrawIndexedIndirectCommand),
            cmd.Count,
            sizeof(VkDrawIndexedIndirectCommand));
    }
}



void End(RenderContext& ctx, FrameContext* frame, RenderedFrameData* renderedFrame)
{
    vkCmdEndRendering(frame->CommandBuffer);

    Renderer::TransitionImageLayout(
        frame->CommandBuffer,
        renderedFrame->Frame.Image,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    VK_CHECK(vkEndCommandBuffer(frame->CommandBuffer));
}

void Submit(RenderContext& ctx, FrameContext* frame, RenderedFrameData* renderedFrame)
{
    VkTimelineSemaphoreSubmitInfo timelineInfo{ VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO };
    timelineInfo.signalSemaphoreValueCount = 1;
    timelineInfo.pSignalSemaphoreValues    = &renderedFrame->FrameSyncID;

    VkSubmitInfo submitInfo{ VK_STRUCTURE_TYPE_SUBMIT_INFO };
    submitInfo.pNext                = &timelineInfo;
    submitInfo.commandBufferCount   = 1;
    submitInfo.pCommandBuffers      = &frame->CommandBuffer;
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores    = &ctx.TimelineSemaphore;

    VK_CHECK(vkQueueSubmit(ctx.Queue, 1, &submitInfo, frame->Fence));
}


}} // End namespace Renderer::Render





