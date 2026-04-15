#include "UIRenderContext.h"
#include "RenderUtils.h"
#include "RenderContext.h" 
#include "PresentContext.h"
#include "ShaderUtils.h"
#include "Log.h"
#include "Timer.h"

#include <RmlUi/Core/Vertex.h>
#include "Maths.h"
#include <glm/gtc/matrix_transform.hpp>
#include <stb_image.h>
#include <cstring>
#include <unordered_map>


namespace {

void CreateDescriptorPool_(Renderer::UIRenderContext& ctx, Renderer::DeviceContext& dev) {
    VkDescriptorPoolSize poolSize{ VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 500 };
    VkDescriptorPoolCreateInfo poolInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
    poolInfo.flags         = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    poolInfo.maxSets       = 500;
    poolInfo.poolSizeCount = 1;
    poolInfo.pPoolSizes    = &poolSize;

    if (VK_OK(vkCreateDescriptorPool(dev.Device, &poolInfo, nullptr, &ctx.Pool))) {
        VkDescriptorPool p = ctx.Pool;
        VkDevice         d = dev.Device;
        ctx.Deletions.PushFunction([d, p]() { vkDestroyDescriptorPool(d, p, nullptr); });
    }
}
void CreatePipeline_(Renderer::UIRenderContext& ctx, Renderer::DeviceContext& dev, VkFormat swapchainFormat) {
    VkDescriptorSetLayoutBinding binding{};
    binding.binding         = 0;
    binding.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    binding.descriptorCount = 1;
    binding.stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutCreateInfo layoutInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
    layoutInfo.bindingCount = 1;
    layoutInfo.pBindings    = &binding;

    if (VK_OK(vkCreateDescriptorSetLayout(dev.Device, &layoutInfo, nullptr, &ctx.DescriptorLayout))) {
        VkDescriptorSetLayout l = ctx.DescriptorLayout;
        VkDevice              d = dev.Device;
        ctx.Deletions.PushFunction([d, l]() { vkDestroyDescriptorSetLayout(d, l, nullptr); });
    }

    VkPushConstantRange pushRange{};
    pushRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    pushRange.offset     = 0;
    pushRange.size       = sizeof(Renderer::UI::PushConstants);

    VkPipelineLayoutCreateInfo pipelineLayoutInfo{ VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
    pipelineLayoutInfo.setLayoutCount = 1;
    pipelineLayoutInfo.pSetLayouts    = &ctx.BindlessTextures.Layout;
    pipelineLayoutInfo.pushConstantRangeCount = 1;
    pipelineLayoutInfo.pPushConstantRanges    = &pushRange;

    if (VK_OK(vkCreatePipelineLayout(dev.Device, &pipelineLayoutInfo, nullptr, &ctx.PipelineLayout))) {
        VkPipelineLayout l = ctx.PipelineLayout;
        VkDevice         d = dev.Device;
        ctx.Deletions.PushFunction([d, l]() { vkDestroyPipelineLayout(d, l, nullptr); });
    }

    auto vertSpv    = Renderer::CompileShader(Renderer::LoadShaderSource("shaders/rml.vert"), shaderc_glsl_vertex_shader,"shaders/rml.vert");
    auto fragSpv    = Renderer::CompileShader(Renderer::LoadShaderSource("shaders/rml.frag"), shaderc_glsl_fragment_shader,"shaders/rml.frag");
    VkShaderModule vertModule = Renderer::CreateShaderModule(dev.Device, vertSpv);
    VkShaderModule fragModule = Renderer::CreateShaderModule(dev.Device, fragSpv);

    VkPipelineShaderStageCreateInfo shaderStages[2] = {};
    shaderStages[0] = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO };
    shaderStages[0].stage  = VK_SHADER_STAGE_VERTEX_BIT;
    shaderStages[0].module = vertModule;
    shaderStages[0].pName  = "main";
    shaderStages[1] = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO };
    shaderStages[1].stage  = VK_SHADER_STAGE_FRAGMENT_BIT;
    shaderStages[1].module = fragModule;
    shaderStages[1].pName  = "main";

    //  VkVertexInputBindingDescription vertexBinding{ 0, sizeof(Renderer::UIVertex), VK_VERTEX_INPUT_RATE_VERTEX };
    //  VkVertexInputAttributeDescription attrs[3] = {
    //      { 0, 0, VK_FORMAT_R32G32_SFLOAT,  offsetof(Rml::Vertex, position)  },
    //      { 1, 0, VK_FORMAT_R8G8B8A8_UNORM, offsetof(Rml::Vertex, colour)    },
    //      { 2, 0, VK_FORMAT_R32G32_SFLOAT,  offsetof(Rml::Vertex, tex_coord) },
    //  };
    //  VkPipelineVertexInputStateCreateInfo vertexInput{ VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
    //  vertexInput.vertexBindingDescriptionCount   = 1;
    //  vertexInput.pVertexBindingDescriptions      = &vertexBinding;
    //  vertexInput.vertexAttributeDescriptionCount = 3;
    //  vertexInput.pVertexAttributeDescriptions    = attrs;    

    // when sending vertex adress
    VkPipelineVertexInputStateCreateInfo vertexInput{ VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
    vertexInput.vertexBindingDescriptionCount   = 0;
    vertexInput.pVertexBindingDescriptions      = nullptr;
    vertexInput.vertexAttributeDescriptionCount = 0;
    vertexInput.pVertexAttributeDescriptions    = nullptr;
    // ----------


    VkPipelineInputAssemblyStateCreateInfo inputAssembly{ VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO };
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineRasterizationStateCreateInfo rasterizer{ VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO };
    rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
    rasterizer.cullMode    = VK_CULL_MODE_NONE;
    rasterizer.frontFace   = VK_FRONT_FACE_CLOCKWISE;
    rasterizer.lineWidth   = 1.0f;

    VkPipelineMultisampleStateCreateInfo multisampling{ VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO };
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineColorBlendAttachmentState colorBlend{};
    colorBlend.colorWriteMask      = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                                     VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    colorBlend.blendEnable         = VK_TRUE;
    colorBlend.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
    colorBlend.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    colorBlend.colorBlendOp        = VK_BLEND_OP_ADD;
    colorBlend.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    colorBlend.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    colorBlend.alphaBlendOp        = VK_BLEND_OP_ADD;

    VkPipelineColorBlendStateCreateInfo blending{ VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO };
    blending.attachmentCount = 1;
    blending.pAttachments    = &colorBlend;

    VkPipelineDepthStencilStateCreateInfo depthStencil{ VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO };
    depthStencil.depthTestEnable  = VK_FALSE;
    depthStencil.depthWriteEnable = VK_FALSE;

    VkDynamicState dynStates[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
    VkPipelineDynamicStateCreateInfo dynamicInfo{ VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO };
    dynamicInfo.dynamicStateCount = 2;
    dynamicInfo.pDynamicStates    = dynStates;

    VkPipelineViewportStateCreateInfo viewportState{ VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO };
    viewportState.viewportCount = 1;
    viewportState.scissorCount  = 1;

    VkPipelineRenderingCreateInfo renderingInfo{ VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO };
    renderingInfo.colorAttachmentCount    = 1;
    renderingInfo.pColorAttachmentFormats = &swapchainFormat;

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
    pipelineInfo.layout              = ctx.PipelineLayout;

    if (VK_OK(vkCreateGraphicsPipelines(dev.Device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &ctx.Pipeline))) {
        VkPipeline p = ctx.Pipeline;
        VkDevice   d = dev.Device;
        ctx.Deletions.PushFunction([d, p]() { vkDestroyPipeline(d, p, nullptr); });
    }

    vkDestroyShaderModule(dev.Device, vertModule, nullptr);
    vkDestroyShaderModule(dev.Device, fragModule, nullptr);
}
void CreateSamplers_(Renderer::UIRenderContext& ctx, Renderer::DeviceContext& dev) {
    VkSamplerCreateInfo samplerInfo{ VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };
    samplerInfo.magFilter        = VK_FILTER_NEAREST;
    samplerInfo.minFilter        = VK_FILTER_NEAREST;
    samplerInfo.addressModeU     = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeV     = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeW     = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.anisotropyEnable = VK_FALSE;
    samplerInfo.maxAnisotropy    = 1.0f;
    samplerInfo.mipmapMode       = VK_SAMPLER_MIPMAP_MODE_NEAREST;

    if (VK_OK(vkCreateSampler(dev.Device, &samplerInfo, nullptr, &ctx.Sampler))) {
        VkSampler s = ctx.Sampler;
        VkDevice  d = dev.Device;
        ctx.Deletions.PushFunction([d, s]() { vkDestroySampler(d, s, nullptr); });
    }

    VkSamplerCreateInfo defaultSamplerInfo{ VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };
    defaultSamplerInfo.magFilter        = VK_FILTER_LINEAR;
    defaultSamplerInfo.minFilter        = VK_FILTER_LINEAR;
    defaultSamplerInfo.addressModeU     = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    defaultSamplerInfo.addressModeV     = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    defaultSamplerInfo.addressModeW     = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    defaultSamplerInfo.anisotropyEnable = VK_FALSE;
    defaultSamplerInfo.maxAnisotropy    = 1.0f;
    defaultSamplerInfo.mipmapMode       = VK_SAMPLER_MIPMAP_MODE_LINEAR;

    if (VK_OK(vkCreateSampler(dev.Device, &defaultSamplerInfo, nullptr, &ctx.DefaultSampler))) {
        VkSampler s = ctx.DefaultSampler;
        VkDevice  d = dev.Device;
        ctx.Deletions.PushFunction([d, s]() { vkDestroySampler(d, s, nullptr); });
    }
}
void CreateDefaultWhiteTexture_(Renderer::UIRenderContext& ctx, Renderer::DeviceContext& dev) {
    uint32_t   whitePixel = 0xFFFFFFFF;
    VkExtent3D size       = { 1, 1, 1 };

    ctx.DefaultWhiteTexture = Renderer::AllocateImage(dev, size,
        VK_FORMAT_R8G8B8A8_UNORM,
        VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT);

    Renderer::PendingUpload pending{};
    Renderer::ImmediateSubmit(ctx.Immediate, dev, [&]() {
        pending = Renderer::UploadImage(dev, ctx.Immediate.CommandBuffer,
            ctx.DefaultWhiteTexture, &whitePixel, sizeof(uint32_t));
    });
    Renderer::FreeUpload(dev, pending);

    uint32_t slot = ctx.BindlessTextures.AllocSlot();
    Renderer::UI::WriteBindlessTexture(ctx.BindlessTextures, dev, ctx.DefaultSampler,
        slot, ctx.DefaultWhiteTexture.ImageView);
}


void InitBindlessRegistry_(Renderer::UIRenderContext& ctx, Renderer::DeviceContext& dev) { 
        // check device limits before allocating
    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(dev.PhysicalDevice, &props);
    
    uint32_t maxDescriptors = std::min({
        props.limits.maxDescriptorSetSampledImages,
        props.limits.maxDescriptorSetSamplers,
        props.limits.maxPerStageDescriptorSampledImages,
        props.limits.maxPerStageDescriptorSamplers
    });
    
    if (ctx.BindlessTextures.Capacity > maxDescriptors) {
        LOG_WARN("Requested bindless capacity {} exceeds device limit {}, clamping",
            ctx.BindlessTextures.Capacity, maxDescriptors);
        ctx.BindlessTextures.Capacity = maxDescriptors;
    }
    
    LOG("Bindless texture capacity: {}", ctx.BindlessTextures.Capacity);

    auto& registry = ctx.BindlessTextures;

    VkDescriptorBindingFlags bindingFlags =
        VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT |
        VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT;

    VkDescriptorSetLayoutBindingFlagsCreateInfo flagsInfo{
        VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO };
    flagsInfo.bindingCount  = 1;
    flagsInfo.pBindingFlags = &bindingFlags;

    VkDescriptorSetLayoutBinding binding{};
    binding.binding         = 0;
    binding.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    binding.descriptorCount = registry.Capacity;
    binding.stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutCreateInfo layoutInfo{
        VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
    layoutInfo.pNext        = &flagsInfo;
    layoutInfo.flags        = VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT;
    layoutInfo.bindingCount = 1;
    layoutInfo.pBindings    = &binding;

    VK_CHECK(vkCreateDescriptorSetLayout(dev.Device, &layoutInfo, nullptr, &registry.Layout));

    VkDescriptorPoolSize poolSize{};
    poolSize.type            = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    poolSize.descriptorCount = registry.Capacity;

    VkDescriptorPoolCreateInfo poolInfo{
        VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
    poolInfo.flags         = VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT;
    poolInfo.maxSets       = 1;
    poolInfo.poolSizeCount = 1;
    poolInfo.pPoolSizes    = &poolSize;

    VK_CHECK(vkCreateDescriptorPool(dev.Device, &poolInfo, nullptr, &registry.Pool));

    VkDescriptorSetAllocateInfo allocInfo{
        VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
    allocInfo.descriptorPool     = registry.Pool;
    allocInfo.descriptorSetCount = 1;
    allocInfo.pSetLayouts        = &registry.Layout;

    VK_CHECK(vkAllocateDescriptorSets(dev.Device, &allocInfo, &registry.Set));

    VkDescriptorPool      p = registry.Pool;
    VkDescriptorSetLayout l = registry.Layout;
    VkDevice              d = dev.Device;
    ctx.Deletions.PushFunction([d, p, l]() {
        vkDestroyDescriptorPool(d, p, nullptr);
        vkDestroyDescriptorSetLayout(d, l, nullptr);
    });
}




} // anonymous namespace



namespace Renderer { namespace UI {
// ---------------------------------------------------------------------------
// Init / Destroy
// ---------------------------------------------------------------------------

void InitContext(UIRenderContext& ctx, DeviceContext& dev, VkFormat swapchainFormat) {  
    ctx.Queue = dev.UIQueue; 
    
    Renderer::InitImmediateContext(ctx.Immediate, dev, dev.UIQueue, dev.QueueFamilies.GraphicsFamily.value());
        ctx.Deletions.PushFunction([&ctx, &dev]() {
        Renderer::DestroyImmediateContext(ctx.Immediate, dev);
    });


    CreateDescriptorPool_(ctx, dev);
    InitBindlessRegistry_(ctx, dev);
    CreatePipeline_(ctx, dev, swapchainFormat);
    CreateSamplers_(ctx, dev); 
    CreateDefaultWhiteTexture_(ctx,dev);

        // Command pool for UI render thread
    VkCommandPoolCreateInfo poolInfo{ VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
    poolInfo.flags            = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    poolInfo.queueFamilyIndex = dev.QueueFamilies.GraphicsFamily.value();
    VK_CHECK(vkCreateCommandPool(dev.Device, &poolInfo, nullptr, &ctx.CommandPool));
    ctx.Deletions.PushFunction([&ctx, &dev]{ vkDestroyCommandPool(dev.Device, ctx.CommandPool, nullptr); });
    
    // Single command buffer
    VkCommandBufferAllocateInfo allocInfo{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
    allocInfo.commandPool        = ctx.CommandPool;
    allocInfo.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandBufferCount = 1;
    VK_CHECK(vkAllocateCommandBuffers(dev.Device, &allocInfo, &ctx.FrameContext.CommandBuffer));
    
    // Fence — start signaled so first wait passes immediately
    VkFenceCreateInfo fenceInfo{ VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    VK_CHECK(vkCreateFence(dev.Device, &fenceInfo, nullptr, &ctx.FrameContext.Fence));
    ctx.Deletions.PushFunction([&ctx, &dev]{ vkDestroyFence(dev.Device, ctx.FrameContext.Fence, nullptr); });
    
    // Timeline semaphore
    VkSemaphoreTypeCreateInfo typeInfo{ VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO };
    typeInfo.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
    typeInfo.initialValue  = 0;
    VkSemaphoreCreateInfo semInfo{ VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
    semInfo.pNext = &typeInfo;
    VK_CHECK(vkCreateSemaphore(dev.Device, &semInfo, nullptr, &ctx.TimelineSemaphore));
    ctx.Deletions.PushFunction([&ctx, &dev]{ vkDestroySemaphore(dev.Device, ctx.TimelineSemaphore, nullptr); });  
    

 
}

void DestroyContext(UIRenderContext& ctx, DeviceContext& dev) {
    LOG("DestroyContext UI");
    ShutdownResources(ctx, dev);
    DeallocateImage(dev, ctx.DefaultWhiteTexture);
    ctx.Deletions.Flush();
}


void ShutdownResources(UIRenderContext& ctx, DeviceContext& dev) {
    for (auto& geo : ctx.GeometryManager) {
        DeallocateBuffer(dev, geo.VertexBuffer);
        DeallocateBuffer(dev, geo.IndexBuffer);
    }
    for (auto& tex : ctx.TextureManager) {
        DeallocateImage(dev, tex.GPUImage);
    }
}  


// ---------------------------------------------------------------------------
// Descriptor sets
// ---------------------------------------------------------------------------

VkDescriptorSet CreateDescriptorSet(UIRenderContext& ctx, DeviceContext& dev, VkImageView imageView) {
    VkDescriptorSet set;
    VkDescriptorSetAllocateInfo allocInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
    allocInfo.descriptorPool     = ctx.Pool;
    allocInfo.descriptorSetCount = 1;
    allocInfo.pSetLayouts        = &ctx.DescriptorLayout;
    vkAllocateDescriptorSets(dev.Device, &allocInfo, &set);

    VkDescriptorImageInfo imageInfo{};
    imageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    imageInfo.imageView   = imageView;
    imageInfo.sampler     = ctx.Sampler;

    VkWriteDescriptorSet write{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
    write.dstSet          = set;
    write.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write.descriptorCount = 1;
    write.pImageInfo      = &imageInfo;
    vkUpdateDescriptorSets(dev.Device, 1, &write, 0, nullptr);

    return set;
}

void FreeDescriptorSet(UIRenderContext& ctx, DeviceContext& dev, VkDescriptorSet& set) {
    if (set == VK_NULL_HANDLE || ctx.Pool == VK_NULL_HANDLE) return;
    vkFreeDescriptorSets(dev.Device, ctx.Pool, 1, &set);
    set = VK_NULL_HANDLE;
}

// ---------------------------------------------------------------------------
// App thread operations
// ---------------------------------------------------------------------------



void CommitCommands(UIRenderContext& ctx, UIData* data) {
 
    if (!data) return;
    uint64_t id = data->SyncID;
    //LOG("Committing UI Commands with SyncID: {}", id);
    ctx.GeometryManager.CommitCommands(id);
    ctx.TextureManager.CommitCommands(id);
}

void PopRecycles(UIRenderContext& ctx) {
    ctx.TextureManager.PopRecycles();
    ctx.GeometryManager.PopRecycles();
}

// ---------------------------------------------------------------------------
// Render thread operations
// ---------------------------------------------------------------------------

void CommitRecycles(UIRenderContext& ctx) {
    ctx.TextureManager.CommitRecycles();
    ctx.GeometryManager.CommitRecycles();
}

void WriteBindlessTexture(BindlessTextureRegistry& registry, DeviceContext& dev,
    VkSampler sampler, uint32_t slot, VkImageView imageView)
{
    VkDescriptorImageInfo imageInfo{};
    imageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    imageInfo.imageView   = imageView;
    imageInfo.sampler     = sampler;

    VkWriteDescriptorSet write{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
    write.dstSet          = registry.Set;
    write.dstBinding      = 0;
    write.dstArrayElement = slot;
    write.descriptorCount = 1;
    write.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write.pImageInfo      = &imageInfo;

    vkUpdateDescriptorSets(dev.Device, 1, &write, 0, nullptr);
}

void UpdateGPUGeometry(UIRenderContext& ctx, DeviceContext& dev,
    FrameContext* frameCtx, UIData* data)
{
    uint64_t CurrentSyncID = data->SyncID;

    std::vector<UIGeometryPacket> packets;
    while (const UIGeometryPacket* next = ctx.GeometryManager.PeekCommandPacket()) {
        if (next->SyncID > CurrentSyncID) break;
        UIGeometryPacket consumed;
        if (ctx.GeometryManager.GetNextCommandPacket(consumed))
            packets.push_back(std::move(consumed));
    }

    std::unordered_map<size_t, uint8_t> indexFlags;
    for (auto& packet : packets)
        for (auto& c : packet.Commands)
        {
            if (auto* create  = std::get_if<UIGeometryCommands::Create>(&c))
                indexFlags[create->Index]  |= 1;
            if (auto* destroy = std::get_if<UIGeometryCommands::Destroy>(&c))
                indexFlags[destroy->Index] |= 2;
        }

    for (auto& packet : packets)
    {
        UIGeometryPacket deferred;
        deferred.SyncID = packet.SyncID;

        for (auto& c : packet.Commands)
        {
            size_t index = 0;
            if (auto* create  = std::get_if<UIGeometryCommands::Create>(&c))  index = create->Index;
            if (auto* destroy = std::get_if<UIGeometryCommands::Destroy>(&c)) index = destroy->Index;

            if ((indexFlags[index] & 3) == 3) continue;

            if (std::get_if<UIGeometryCommands::Destroy>(&c))
                deferred.Commands.push_back(c);
            else
                ProcessGeometryCommand(ctx, dev, frameCtx, c);
        }

        if (!deferred.Commands.empty())
            ctx.GeometryManager.AddDeferredPacket(std::move(deferred));
    }

    if (frameCtx)
    {
        VkMemoryBarrier barrier{ VK_STRUCTURE_TYPE_MEMORY_BARRIER };
        barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT | VK_ACCESS_INDEX_READ_BIT;
        vkCmdPipelineBarrier(frameCtx->CommandBuffer,
            VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_VERTEX_INPUT_BIT,
            0, 1, &barrier, 0, nullptr, 0, nullptr);
    }
}

void ProcessGeometryCommand(UIRenderContext& ctx, DeviceContext& dev,
    FrameContext* frameCtx, UIGeometryCommand& cmd)
{
    if (auto* c = std::get_if<UIGeometryCommands::Create>(&cmd))
    {
        if (c->Vertices.empty() || c->Indices.empty()) {
            LOG_WARN("Attempting to allocate empty UI geometry for index {}", c->Index);
            return;
        }
        if (!frameCtx) {
            LOG_ERROR("Attempting to allocate geometry for index {} with no frame context", c->Index);
            return;
        }
        UIGeometryResource res;
        res.IndexCount = static_cast<uint32_t>(c->Indices.size());
        size_t vertexBufferSize = c->Vertices.size() * sizeof(Renderer::UIVertex);
        size_t indexBufferSize  = c->Indices.size()  * sizeof(int);

        PendingUpload vertUpload = UploadBuffer(dev, frameCtx->CommandBuffer, res.VertexBuffer,
            vertexBufferSize,
            VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
            VMA_MEMORY_USAGE_GPU_ONLY,
            c->Vertices.data());

        PendingUpload idxUpload = UploadBuffer(dev, frameCtx->CommandBuffer, res.IndexBuffer,
            indexBufferSize,
            VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
            VMA_MEMORY_USAGE_GPU_ONLY,
            c->Indices.data());

        frameCtx->PendingUploads.push_back(vertUpload);
        frameCtx->PendingUploads.push_back(idxUpload); 

        VkBufferDeviceAddressInfo addrInfo{ VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO };
        addrInfo.buffer = res.VertexBuffer.Buffer;
        res.VertexBufferAddress = vkGetBufferDeviceAddress(dev.Device, &addrInfo);
        ctx.GeometryManager.Set(c->Index, std::move(res));
    }
    else if (auto* c = std::get_if<UIGeometryCommands::Destroy>(&cmd))
    {
        if (ctx.GeometryManager.Exists(c->Index))
        {
            UIGeometryResource& res = ctx.GeometryManager.Get(c->Index);
            DeallocateBuffer(dev, res.VertexBuffer);
            DeallocateBuffer(dev, res.IndexBuffer);
        }
        ctx.GeometryManager.AddRecycle(c->Index);
    }
}

void UpdateGPUTextures(UIRenderContext& ctx, DeviceContext& dev,
    FrameContext* frameCtx, UIData* data)
{
    uint64_t CurrentSyncID = data->SyncID;

    std::vector<UITexturePacket> packets;
    while (const UITexturePacket* next = ctx.TextureManager.PeekCommandPacket()) {
        if (next->SyncID > CurrentSyncID) break;
        UITexturePacket consumed;
        if (ctx.TextureManager.GetNextCommandPacket(consumed))
            packets.push_back(std::move(consumed));
    }

    std::unordered_map<size_t, uint8_t> indexFlags;
    for (auto& packet : packets)
        for (auto& c : packet.Commands)
        {
            if (auto* create  = std::get_if<UITextureCommands::Create>(&c))
                indexFlags[create->Index]  |= 1;
            if (auto* destroy = std::get_if<UITextureCommands::Destroy>(&c))
                indexFlags[destroy->Index] |= 2;
        }

    for (auto& packet : packets)
    {
        UITexturePacket deferred;
        deferred.SyncID = packet.SyncID;

        for (auto& c : packet.Commands)
        {
            size_t index = 0;
            if (auto* create  = std::get_if<UITextureCommands::Create>(&c))     index = create->Index;
            if (auto* destroy = std::get_if<UITextureCommands::Destroy>(&c))    index = destroy->Index;
            if (auto* reg     = std::get_if<UITextureCommands::RegisterGPU>(&c)) index = reg->Index;
            if (auto* update  = std::get_if<UITextureCommands::Update>(&c))     index = update->Index;

            if ((indexFlags[index] & 3) == 3) continue;

            if (std::get_if<UITextureCommands::Destroy>(&c))
                deferred.Commands.push_back(c);
            else
                ProcessTextureCommand(ctx, dev, frameCtx, c);
        }

        if (!deferred.Commands.empty())
            ctx.TextureManager.AddDeferredPacket(std::move(deferred));
    }

    if (frameCtx)
    {
        VkMemoryBarrier barrier{ VK_STRUCTURE_TYPE_MEMORY_BARRIER };
        barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        vkCmdPipelineBarrier(frameCtx->CommandBuffer,
            VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
            0, 1, &barrier, 0, nullptr, 0, nullptr);
    }
}

void ProcessTextureCommand(UIRenderContext& ctx, DeviceContext& dev,
    FrameContext* frameCtx, UITextureCommand& cmd)
{
    if (auto* c = std::get_if<UITextureCommands::Create>(&cmd))
    {
        if (!frameCtx) {
            LOG_ERROR("Attempting to allocate Texture for index {} with no frame context", c->Index);
            return;
        }
        UITextureResource newTex;
        VkExtent3D extent = { c->Width, c->Height, 1 };  

        newTex.GPUImage = AllocateImage(dev, extent, VK_FORMAT_R8G8B8A8_UNORM,
            VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT); 

        size_t size = (size_t)c->Width * c->Height * 4;
        PendingUpload upload = UploadImage(dev, frameCtx->CommandBuffer, newTex.GPUImage, c->pRawData, size);
        frameCtx->PendingUploads.push_back(upload);   

        newTex.BindlessIndex = ctx.BindlessTextures.AllocSlot();
        WriteBindlessTexture(ctx.BindlessTextures, dev, ctx.DefaultSampler, newTex.BindlessIndex, newTex.GPUImage.ImageView);    

        ctx.TextureManager.Set(c->Index, std::move(newTex));
        free(c->pRawData);  
        LOG("Allocated UI Texture {}", c->Index);
    }
    else if (auto* c = std::get_if<UITextureCommands::Destroy>(&cmd))
    {
        if (ctx.TextureManager.Exists(c->Index))
        {
            UITextureResource& tex = ctx.TextureManager.Get(c->Index);
            ctx.BindlessTextures.FreeSlot(tex.BindlessIndex);
            if (tex.GPUImage.Image != VK_NULL_HANDLE && !tex.OwnedByEngine)
                DeallocateImage(dev, tex.GPUImage);
        }
        ctx.TextureManager.AddRecycle(c->Index); 
        LOG("Deallocated UI Texture {}", c->Index);
    }
    else if (auto* c = std::get_if<UITextureCommands::RegisterGPU>(&cmd))
    {
        UITextureResource newTex;
        newTex.GPUImage.ImageView = c->ImageView;
        newTex.GPUImage.Image     = VK_NULL_HANDLE;
        newTex.OwnedByEngine      = true;
        newTex.BindlessIndex      = ctx.BindlessTextures.AllocSlot();
        WriteBindlessTexture(ctx.BindlessTextures, dev, ctx.DefaultSampler, newTex.BindlessIndex, c->ImageView);
        ctx.TextureManager.Set(c->Index, std::move(newTex));
    }
    else if (auto* c = std::get_if<UITextureCommands::Update>(&cmd))
    {
        if (ctx.TextureManager.Exists(c->Index))
        {
            UITextureResource& tex = ctx.TextureManager.Get(c->Index);
            tex.GPUImage.ImageView = c->ImageView;
            WriteBindlessTexture(ctx.BindlessTextures, dev, ctx.DefaultSampler, tex.BindlessIndex, c->ImageView);
        }
    }
}

//  void ProcessTextureCommand(UIRenderContext& ctx, DeviceContext& dev,
//      FrameContext* frameCtx, UITextureCommand& cmd)
//  {
//      if (auto* c = std::get_if<UITextureCommands::Create>(&cmd))
//      {
//          if (!frameCtx) {
//              LOG_ERROR("Attempting to allocate Texture for index {} with no frame context", c->Index);
//              return;
//          }
//          UITextureResource newTex;
//          VkExtent3D extent = { c->Width, c->Height, 1 };
//          newTex.GPUImage = AllocateImage(dev, extent, VK_FORMAT_R8G8B8A8_UNORM,
//              VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT);
//          size_t size = (size_t)c->Width * c->Height * 4;
//          PendingUpload upload = UploadImage(dev, frameCtx->CommandBuffer, newTex.GPUImage, c->pRawData, size);
//          frameCtx->PendingUploads.push_back(upload);
//          newTex.DescriptorSet = CreateDescriptorSet(ctx, dev, newTex.GPUImage.ImageView);
//          ctx.TextureManager.Set(c->Index, std::move(newTex));
//          free(c->pRawData);
//      }
//      else if (auto* c = std::get_if<UITextureCommands::Destroy>(&cmd))
//      {
//          if (ctx.TextureManager.Exists(c->Index))
//          {
//              UITextureResource& tex = ctx.TextureManager.Get(c->Index);
//              if (tex.DescriptorSet != VK_NULL_HANDLE)
//                  FreeDescriptorSet(ctx, dev, tex.DescriptorSet);
//              if (tex.GPUImage.Image != VK_NULL_HANDLE && !tex.OwnedByEngine)
//                  DeallocateImage(dev, tex.GPUImage);
//          }
//          ctx.TextureManager.AddRecycle(c->Index);
//      }
//      else if (auto* c = std::get_if<UITextureCommands::RegisterGPU>(&cmd))
//      {
//          UITextureResource newTex;
//          newTex.GPUImage.ImageView = c->ImageView;
//          newTex.GPUImage.Image     = VK_NULL_HANDLE;
//          newTex.DescriptorSet      = CreateDescriptorSet(ctx, dev, c->ImageView);
//          newTex.OwnedByEngine      = true;
//          ctx.TextureManager.Set(c->Index, std::move(newTex));
//      }
//      else if (auto* c = std::get_if<UITextureCommands::Update>(&cmd))
//      {
//          if (ctx.TextureManager.Exists(c->Index))
//          {
//              UITextureResource& tex = ctx.TextureManager.Get(c->Index);
//              if (tex.DescriptorSet != VK_NULL_HANDLE)
//                  FreeDescriptorSet(ctx, dev, tex.DescriptorSet);
//              tex.GPUImage.ImageView = c->ImageView;
//              tex.DescriptorSet      = CreateDescriptorSet(ctx, dev, c->ImageView);
//          }
//      }
//  }





void FlushDeferredRenderCommands(UIRenderContext& ctx, DeviceContext& dev, FrameContext *frame, uint64_t syncID)
{
    // Flush deferred geometry destroys that are safe to execute
    for (auto& packet : ctx.GeometryManager.FlushDeferred(syncID))
        for (auto& cmd : packet.Commands)
            ProcessGeometryCommand(ctx, dev, nullptr, cmd);

    // Flush deferred texture destroys that are safe to execute
    for (auto& packet : ctx.TextureManager.FlushDeferred(syncID))
        for (auto& cmd : packet.Commands)
            ProcessTextureCommand(ctx, dev, nullptr, cmd);   

                 
    for (auto& upload : frame->PendingUploads) {
        vmaDestroyBuffer(dev.Allocator, upload.Buffer, upload.Allocation);
    } 
    frame->PendingUploads.clear(); 
            
}

void ResizeRenderedFrame(UIRenderContext& ctx, PresentContext& presentCtx, DeviceContext& dev, RenderedFrameData* renderedFrame)
{
    uint32_t width  = ctx.TargetWidth.load(std::memory_order_acquire);
    uint32_t height = ctx.TargetHeight.load(std::memory_order_acquire);

    if (width == 0 || height == 0) return;

    bool needsResize = renderedFrame->Frame.Extent.width  != width ||
                       renderedFrame->Frame.Extent.height != height;

    if (!needsResize) return;   
    // Wait for present thread and this thread to finish before resizing
    std::vector<VkSemaphore> waitSems   = { ctx.TimelineSemaphore,       renderedFrame->PresentDoneTimeline };
    std::vector<uint64_t>    waitValues = { renderedFrame->FrameSyncID,   renderedFrame->PresentDoneSyncID   };
    
    VkSemaphoreWaitInfo waitInfo{ VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO };
    waitInfo.semaphoreCount = (uint32_t)waitSems.size();
    waitInfo.pSemaphores    = waitSems.data();
    waitInfo.pValues        = waitValues.data();
    vkWaitSemaphores(dev.Device, &waitInfo, UINT64_MAX);  


    VkFormat format = renderedFrame->Frame.Format;
    DeallocateImage(dev, renderedFrame->Frame);
    VkExtent3D extent = { width, height, 1 };
    VkImageUsageFlags usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
                              VK_IMAGE_USAGE_SAMPLED_BIT          |
                              VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    renderedFrame->Frame = AllocateImage(dev, extent, format, usage);

    // Update present thread descriptor set
    VkDescriptorImageInfo imageInfo{};
    imageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    imageInfo.imageView   = renderedFrame->Frame.ImageView;
    imageInfo.sampler     = presentCtx.Sampler;

    VkWriteDescriptorSet write{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
    write.dstSet          = renderedFrame->WarpDescriptorSet;
    write.dstBinding      = 0;
    write.descriptorCount = 1;
    write.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write.pImageInfo      = &imageInfo;

    vkUpdateDescriptorSets(dev.Device, 1, &write, 0, nullptr);
}


void Begin(UIRenderContext& ctx, DeviceContext& dev, UIData* data, FrameContext* frame, RenderedFrameData* renderedFrame)
{   

    vkResetFences(dev.Device, 1, &frame->Fence);
    vkResetCommandBuffer(frame->CommandBuffer, 0);

    VkCommandBufferBeginInfo BeginInfo{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
    BeginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(frame->CommandBuffer, &BeginInfo);

    UpdateGPUTextures(ctx, dev, frame, data);
    UpdateGPUGeometry(ctx, dev, frame, data);

    Renderer::TransitionImageLayout(
        frame->CommandBuffer,
        renderedFrame->Frame.Image,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

    VkRenderingAttachmentInfo ColorAttachment{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
    ColorAttachment.imageView   = renderedFrame->Frame.ImageView;
    ColorAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    ColorAttachment.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
    ColorAttachment.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    ColorAttachment.clearValue  = { 0.0f, 0.0f, 0.0f, 0.0f };

    VkRenderingInfo RenderInfo{ VK_STRUCTURE_TYPE_RENDERING_INFO };
    RenderInfo.renderArea        = { {0, 0}, { renderedFrame->Frame.Extent.width, renderedFrame->Frame.Extent.height } };
    RenderInfo.layerCount        = 1;
    RenderInfo.colorAttachmentCount = 1;
    RenderInfo.pColorAttachments = &ColorAttachment;

    // VkViewport Viewport{ 0.0f, 0.0f,
    //     (float)renderedFrame->Frame.Extent.width,
    //     (float)renderedFrame->Frame.Extent.height,
    //     0.0f, 1.0f };
    // vkCmdSetViewport(frame->CommandBuffer, 0, 1, &Viewport);

    VkRect2D Scissor{ {0, 0}, { renderedFrame->Frame.Extent.width, renderedFrame->Frame.Extent.height } };
    vkCmdSetScissor(frame->CommandBuffer, 0, 1, &Scissor);

    vkCmdBeginRendering(frame->CommandBuffer, &RenderInfo);
}


void Render(UIRenderContext& ctx, 
            UIData* data, 
            FrameContext* frameCtx,
            RenderedFrameData* renderedFrame)
{
    if (!data || data->UIElements.empty()) return;

    vkCmdBindPipeline(frameCtx->CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, ctx.Pipeline);

    VkViewport viewport{};
    viewport.x        = 0.0f;
    viewport.y        = 0.0f;
    //viewport.width    = renderedFrame->Frame.Extent.width ;
    //viewport.height   = renderedFrame->Frame.Extent.height; 
    uint32_t windowWidth  = ctx.TargetWidth.load(std::memory_order_acquire);
    uint32_t windowHeight = ctx.TargetHeight.load(std::memory_order_acquire);
    viewport.width    = windowWidth;
    viewport.height   = windowHeight; 

    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(frameCtx->CommandBuffer, 0, 1, &viewport);

    Maths::Mat4 projection = Maths::Orthographic(0.0f, viewport.width, 0.0f, viewport.height, -1.0f, 1.0f);  

        // bind bindless descriptor set once
    vkCmdBindDescriptorSets(frameCtx->CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
        ctx.PipelineLayout, 0, 1, &ctx.BindlessTextures.Set, 0, nullptr);


    VkDescriptorSet currentSet    = VK_NULL_HANDLE;
    VkRect2D        currentScissor = { {-1, -1}, {0, 0} }; // invalid sentinel

    uint32_t descriptorChanges = 0;
    uint32_t scissorChanges    = 0;
    uint32_t elementIndex = 0;
    for (const auto& element : data->UIElements) {
        size_t geoIndex = static_cast<size_t>(element.Geometry) - 1;
        if (element.Geometry == 0 || !ctx.GeometryManager.Exists(geoIndex)) continue;
        UIGeometryResource& geo = ctx.GeometryManager.Get(geoIndex);
        if (geo.VertexBuffer.Buffer == VK_NULL_HANDLE) continue;

        vkCmdBindIndexBuffer(frameCtx->CommandBuffer, geo.IndexBuffer.Buffer, 0, VK_INDEX_TYPE_UINT32);

        // only bind new scissor if it changes
        VkRect2D scissor = element.ScissorEnabled
            ? element.ScissorRect
            : VkRect2D{ {0, 0}, {renderedFrame->Frame.Extent.width, renderedFrame->Frame.Extent.height} };
        if (memcmp(&scissor, &currentScissor, sizeof(VkRect2D)) != 0) {
            vkCmdSetScissor(frameCtx->CommandBuffer, 0, 1, &scissor);
            currentScissor = scissor;
            scissorChanges++;
        }
        // now bindless
        // // only bind new set if it changes
        // VkDescriptorSet set = ctx.DefaultWhiteTextureSet;
        // if (element.Texture != 0 && ctx.TextureManager.Exists(texIndex))
        //     set = ctx.TextureManager.Get(texIndex).DescriptorSet;
        // 
        // if (set != currentSet) { 
        //     LOG("Descriptor change at element {}: texture handle {}", elementIndex, element.Texture);
        //     vkCmdBindDescriptorSets(frameCtx->CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
        //         ctx.PipelineLayout, 0, 1, &set, 0, nullptr);
        //     currentSet = set;
        //     descriptorChanges++;
        // }

        uint32_t texIndex = 0;
        if (element.Texture != 0) {
            size_t texIdx = static_cast<size_t>(element.Texture) - 1;
            if (ctx.TextureManager.Exists(texIdx)) {
                uint32_t bindlessIdx = ctx.TextureManager.Get(texIdx).BindlessIndex;
                if (bindlessIdx < ctx.BindlessTextures.NextSlot)
                    texIndex = bindlessIdx;
            }
        }


        Renderer::UI::PushConstants pc;
        pc.Transform           = projection * element.Transform;
        pc.VertexBufferAddress = geo.VertexBufferAddress; 
        pc.TextureIndex        = texIndex;
        vkCmdPushConstants(frameCtx->CommandBuffer, ctx.PipelineLayout,
            VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
            0, sizeof(Renderer::UI::PushConstants), &pc);

        vkCmdDrawIndexed(frameCtx->CommandBuffer, geo.IndexCount, 1, 0, 0, 0); 
        elementIndex++;
    } 

    // LOG("UI elements: {}, scissor changes: {}, descriptor changes: {}",
    // data->UIElements.size(),
    // scissorChanges,
    // descriptorChanges);
}




void End(UIRenderContext& ctx, FrameContext* frameCtx, RenderedFrameData* renderedFrame)
{
    vkCmdEndRendering(frameCtx->CommandBuffer);

    Renderer::TransitionImageLayout(
        frameCtx->CommandBuffer,
        renderedFrame->Frame.Image,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    VK_CHECK(vkEndCommandBuffer(frameCtx->CommandBuffer));
}


void Submit(UIRenderContext& ctx, FrameContext* frameCtx, RenderedFrameData* renderedFrame)
{
    VkTimelineSemaphoreSubmitInfo timelineInfo{ VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO };
    timelineInfo.signalSemaphoreValueCount = 1;
    timelineInfo.pSignalSemaphoreValues    = &renderedFrame->FrameSyncID;

    VkSubmitInfo SubmitInfo{ VK_STRUCTURE_TYPE_SUBMIT_INFO };
    SubmitInfo.pNext                = &timelineInfo;
    SubmitInfo.commandBufferCount   = 1;
    SubmitInfo.pCommandBuffers      = &frameCtx->CommandBuffer;
    SubmitInfo.signalSemaphoreCount = 1;
    SubmitInfo.pSignalSemaphores    = &ctx.TimelineSemaphore;

    //LOG("UI: calling Submit");
    VkResult submitResult = vkQueueSubmit(ctx.Queue, 1, &SubmitInfo, frameCtx->Fence);
    //LOG("UI: submit result = {}", (int)submitResult);
    VK_CHECK(submitResult);
}






}} // End namespace Renderer::UI