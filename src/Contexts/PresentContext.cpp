#include "PresentContext.h"
#include "RenderContext.h"  

#include "RenderUtils.h"

#include "ShaderUtils.h"
#include "Log.h"   

#include <glm/glm.hpp>
#include <algorithm>
#include <vector>
#include <iostream>

// ---------------------------------------------------------------------------
// Internal helpers
// ---------------------------------------------------------------------------

namespace {

void CreateSwapchain_(Renderer::PresentContext& PRctx, Renderer::DeviceContext& dev) {
    auto& ctx = PRctx.CurrentSwapchain;
    
    VkSurfaceCapabilitiesKHR capabilities;
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(dev.PhysicalDevice, dev.Surface, &capabilities);
    uint32_t imageCount = capabilities.minImageCount + 1;
    if (capabilities.maxImageCount > 0 && imageCount > capabilities.maxImageCount) {
        imageCount = capabilities.maxImageCount;
    }
    uint32_t w = static_cast<uint32_t>(PRctx.TargetWidth.load(std::memory_order_acquire));
    uint32_t h = static_cast<uint32_t>(PRctx.TargetHeight.load(std::memory_order_acquire));
    ctx.Extent = {
        std::max((uint32_t)1, std::clamp(w, capabilities.minImageExtent.width,  capabilities.maxImageExtent.width)),
        std::max((uint32_t)1, std::clamp(h, capabilities.minImageExtent.height, capabilities.maxImageExtent.height))
    };    
    
    VkSwapchainPresentScalingCreateInfoEXT scalingInfo{ VK_STRUCTURE_TYPE_SWAPCHAIN_PRESENT_SCALING_CREATE_INFO_EXT };
    scalingInfo.scalingBehavior = VK_PRESENT_SCALING_ONE_TO_ONE_BIT_EXT;  
    VkSwapchainCreateInfoKHR createInfo{ VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR };
    createInfo.pNext            = &scalingInfo;
    createInfo.surface          = dev.Surface;
    createInfo.minImageCount    = imageCount;
    createInfo.imageFormat      = ctx.ImageFormat;
    createInfo.imageColorSpace  = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    createInfo.imageExtent      = ctx.Extent;
    createInfo.imageArrayLayers = 1;
    createInfo.imageUsage       = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    createInfo.preTransform     = capabilities.currentTransform;
    createInfo.compositeAlpha   = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    //createInfo.presentMode    = VK_PRESENT_MODE_IMMEDIATE_KHR; 
    //createInfo.presentMode      = VK_PRESENT_MODE_FIFO_KHR;   
    
    // Fast resizing with Immediate mode causes a full PC freeze, so swap to fifo when resizing;
    createInfo.presentMode      = ctx.UsingFifo ? VK_PRESENT_MODE_FIFO_KHR : VK_PRESENT_MODE_IMMEDIATE_KHR; 
    createInfo.clipped          = VK_TRUE;
    createInfo.oldSwapchain     = ctx.Swapchain;
    //createInfo.flags            = VK_SWAPCHAIN_CREATE_DEFERRED_MEMORY_ALLOCATION_BIT_EXT;

    ctx.PendingDestroySwapchain  = ctx.Swapchain;
    ctx.PendingDestroyImageViews = ctx.ImageViews;
    ctx.ImageViews.clear();

    //VK_CHECK(vkCreateSwapchainKHR(dev.Device, &createInfo, nullptr, &ctx.Swapchain));

    VK_CHECK(vkCreateSwapchainKHR(dev.Device, &createInfo, nullptr, &ctx.Swapchain));

    
    uint32_t imgCount = 0;
    vkGetSwapchainImagesKHR(dev.Device, ctx.Swapchain, &imgCount, nullptr);
    ctx.Images.resize(imgCount);
    vkGetSwapchainImagesKHR(dev.Device, ctx.Swapchain, &imgCount, ctx.Images.data());
    ctx.ImageViews.resize(imgCount);
    for (size_t i = 0; i < imgCount; i++) {
        VkImageViewCreateInfo viewInfo{ VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO };
        viewInfo.image                           = ctx.Images[i];
        viewInfo.viewType                        = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.format                          = ctx.ImageFormat;
        viewInfo.components                      = {
            VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY,
            VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY
        };
        viewInfo.subresourceRange.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT;
        viewInfo.subresourceRange.baseMipLevel   = 0;
        viewInfo.subresourceRange.levelCount     = 1;
        viewInfo.subresourceRange.baseArrayLayer = 0;
        viewInfo.subresourceRange.layerCount     = 1;
        VK_CHECK(vkCreateImageView(dev.Device, &viewInfo, nullptr, &ctx.ImageViews[i]));
    } 



    LOG("Swapchain recreated: {}x{} | {} images | mode: {}", 
    ctx.Extent.width, ctx.Extent.height, imgCount,
    ctx.UsingFifo ? "FIFO" : "IMMEDIATE");
    for (uint32_t i = 0; i < imgCount; i++) {
        LOG("  Image[{}]: 0x{:x}", i, (uint64_t)ctx.Images[i]);
    }
}


void CreateCommandPool_(Renderer::PresentContext& ctx, Renderer::DeviceContext& dev) {
    uint32_t queueFamily = dev.QueueFamilies.GraphicsFamily.value();

    VkCommandPoolCreateInfo poolInfo{ VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
    poolInfo.flags            = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    poolInfo.queueFamilyIndex = queueFamily;
    if (VK_OK(vkCreateCommandPool(dev.Device, &poolInfo, nullptr, &ctx.CommandPool))) {
        VkCommandPool p = ctx.CommandPool;
        VkDevice      d = dev.Device;
        ctx.Deletions.PushFunction([d, p]() { vkDestroyCommandPool(d, p, nullptr); });
    }
}

void CreateSubmitContext_(Renderer::PresentContext& ctx, Renderer::DeviceContext& dev) {
    // Destroy existing
    for (auto& sc : ctx.SubmitContexts) {
        if (sc.CompositeFinishedFence  != VK_NULL_HANDLE) { vkDestroyFence(dev.Device, sc.CompositeFinishedFence, nullptr);       sc.CompositeFinishedFence = VK_NULL_HANDLE; }
        if (sc.ImageAvailableSemaphore != VK_NULL_HANDLE) { vkDestroySemaphore(dev.Device, sc.ImageAvailableSemaphore, nullptr);  sc.ImageAvailableSemaphore = VK_NULL_HANDLE; }
        if (sc.CommandBuffer != VK_NULL_HANDLE) { vkFreeCommandBuffers(dev.Device, ctx.CommandPool, 1, &sc.CommandBuffer); sc.CommandBuffer = VK_NULL_HANDLE; }
    }
    ctx.SubmitContexts.clear();

    VkSemaphoreCreateInfo semInfo  { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
    VkFenceCreateInfo     fenceInfo{ VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    ctx.SubmitContexts.resize(Renderer::FRAME_CONTEXT_COUNT);
    int i = 0;
    for (auto& sc : ctx.SubmitContexts) {
        vkCreateSemaphore(dev.Device, &semInfo,   nullptr, &sc.ImageAvailableSemaphore);
        vkCreateFence    (dev.Device, &fenceInfo, nullptr, &sc.CompositeFinishedFence);
        VkCommandBufferAllocateInfo allocInfo{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
        allocInfo.commandPool        = ctx.CommandPool;
        allocInfo.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        allocInfo.commandBufferCount = 1;
        VK_CHECK(vkAllocateCommandBuffers(dev.Device, &allocInfo, &sc.CommandBuffer));
        LOG("SubmitContexts[{}] ImageAvailableSemaphore: 0x{:x}", i, (uint64_t)sc.ImageAvailableSemaphore);
        LOG("SubmitContexts[{}] CompositeFinishedFence:  0x{:x}", i, (uint64_t)sc.CompositeFinishedFence);
        i++;
    }
}

void DestroySubmitContext_(Renderer::PresentContext& ctx, Renderer::DeviceContext& dev) {
    for (auto& sc : ctx.SubmitContexts) {
        if (sc.CompositeFinishedFence  != VK_NULL_HANDLE) { vkDestroyFence(dev.Device, sc.CompositeFinishedFence, nullptr);       sc.CompositeFinishedFence = VK_NULL_HANDLE; }
        if (sc.ImageAvailableSemaphore != VK_NULL_HANDLE) { vkDestroySemaphore(dev.Device, sc.ImageAvailableSemaphore, nullptr);  sc.ImageAvailableSemaphore = VK_NULL_HANDLE; }
        if (sc.CommandBuffer != VK_NULL_HANDLE) { vkFreeCommandBuffers(dev.Device, ctx.CommandPool, 1, &sc.CommandBuffer); sc.CommandBuffer = VK_NULL_HANDLE; }
    }
    ctx.SubmitContexts.clear();
}


void CreateSwapchainSyncObjects_(Renderer::PresentContext& ctx, Renderer::DeviceContext& dev) {
    // Destroy existing
    for (auto& sync : ctx.SwapchainSyncObjects) {
        if (sync.ImageAvailableSemaphore    != VK_NULL_HANDLE) { vkDestroySemaphore(dev.Device, sync.ImageAvailableSemaphore, nullptr);    sync.ImageAvailableSemaphore = VK_NULL_HANDLE; }
        if (sync.CompositeFinishedSemaphore != VK_NULL_HANDLE) { vkDestroySemaphore(dev.Device, sync.CompositeFinishedSemaphore, nullptr); sync.CompositeFinishedSemaphore = VK_NULL_HANDLE; }
        if (sync.ImageReleasedFence         != VK_NULL_HANDLE) { vkDestroyFence(dev.Device, sync.ImageReleasedFence, nullptr);             sync.ImageReleasedFence = VK_NULL_HANDLE; }
    }
    ctx.SwapchainSyncObjects.clear();

    VkSemaphoreCreateInfo semInfo  { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
    VkFenceCreateInfo     fenceInfo{ VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    ctx.SwapchainSyncObjects.resize(ctx.CurrentSwapchain.Images.size());
    int i = 0;
    for (auto& sync : ctx.SwapchainSyncObjects) {
        vkCreateSemaphore(dev.Device, &semInfo,   nullptr, &sync.ImageAvailableSemaphore);
        vkCreateSemaphore(dev.Device, &semInfo,   nullptr, &sync.CompositeFinishedSemaphore);
        vkCreateFence    (dev.Device, &fenceInfo, nullptr, &sync.ImageReleasedFence);
        LOG("SwapchainSyncObjects[{}] ImageAvailableSemaphore:    0x{:x}", i, (uint64_t)sync.ImageAvailableSemaphore);
        LOG("SwapchainSyncObjects[{}] CompositeFinishedSemaphore: 0x{:x}", i, (uint64_t)sync.CompositeFinishedSemaphore);
        LOG("SwapchainSyncObjects[{}] ImageReleasedFence:         0x{:x}", i, (uint64_t)sync.ImageReleasedFence);
        i++;
    }
}

void DestroySwapchainSyncObjects_(Renderer::PresentContext& ctx, Renderer::DeviceContext& dev) {
    for (auto& sync : ctx.SwapchainSyncObjects) {
        if (sync.ImageAvailableSemaphore    != VK_NULL_HANDLE) { vkDestroySemaphore(dev.Device, sync.ImageAvailableSemaphore, nullptr);    sync.ImageAvailableSemaphore = VK_NULL_HANDLE; }
        if (sync.CompositeFinishedSemaphore != VK_NULL_HANDLE) { vkDestroySemaphore(dev.Device, sync.CompositeFinishedSemaphore, nullptr); sync.CompositeFinishedSemaphore = VK_NULL_HANDLE; }
        if (sync.ImageReleasedFence         != VK_NULL_HANDLE) { vkDestroyFence(dev.Device, sync.ImageReleasedFence, nullptr);             sync.ImageReleasedFence = VK_NULL_HANDLE; }
    }
    ctx.SwapchainSyncObjects.clear();
}

void CreateWarpDescriptorInfrastructure_(Renderer::PresentContext& ctx, Renderer::DeviceContext& dev) {
    VkDescriptorSetLayoutBinding binding{};
    binding.binding         = 0;
    binding.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    binding.descriptorCount = 1;
    binding.stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutCreateInfo layoutInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
    layoutInfo.bindingCount = 1;
    layoutInfo.pBindings    = &binding;

    if (VK_OK(vkCreateDescriptorSetLayout(dev.Device, &layoutInfo, nullptr, &ctx.WarpDescriptorLayout))) {
        VkDescriptorSetLayout l = ctx.WarpDescriptorLayout;
        VkDevice              d = dev.Device;
        ctx.Deletions.PushFunction([d, l]() { vkDestroyDescriptorSetLayout(d, l, nullptr); });
    }

    // 2 sets per slot (scene + UI) * 3 slots = 6 sets total
    VkDescriptorPoolSize poolSize{ VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 6 };
    VkDescriptorPoolCreateInfo poolInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
    poolInfo.maxSets       = 6;
    poolInfo.poolSizeCount = 1;
    poolInfo.pPoolSizes    = &poolSize;

    if (VK_OK(vkCreateDescriptorPool(dev.Device, &poolInfo, nullptr, &ctx.Pool))) {
        VkDescriptorPool p = ctx.Pool;
        VkDevice         d = dev.Device;
        ctx.Deletions.PushFunction([d, p]() { vkDestroyDescriptorPool(d, p, nullptr); });
    }
}





void CreateWarpPipeline_(Renderer::PresentContext& ctx, Renderer::DeviceContext& dev) {
    VkPushConstantRange pushConstant{};
    pushConstant.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
    pushConstant.offset     = 0;
    pushConstant.size       = sizeof(Renderer::WarpPushConstant);

    VkPipelineLayoutCreateInfo layoutInfo{ VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
    layoutInfo.setLayoutCount         = 1;
    layoutInfo.pSetLayouts            = &ctx.WarpDescriptorLayout;
    layoutInfo.pushConstantRangeCount = 1;
    layoutInfo.pPushConstantRanges    = &pushConstant;

    if (VK_OK(vkCreatePipelineLayout(dev.Device, &layoutInfo, nullptr, &ctx.WarpPipelineLayout))) {
        VkPipelineLayout l = ctx.WarpPipelineLayout;
        VkDevice         d = dev.Device;
        ctx.Deletions.PushFunction([d, l]() { vkDestroyPipelineLayout(d, l, nullptr); });
    }

    auto vertSpv = Renderer::CompileShader(Renderer::LoadShaderSource("shaders/warp.vert"), shaderc_glsl_vertex_shader,"shaders/warp.vert");
    auto fragSpv = Renderer::CompileShader(Renderer::LoadShaderSource("shaders/warp.frag"), shaderc_glsl_fragment_shader,"shaders/warp.frag");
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

    VkPipelineVertexInputStateCreateInfo vertexInput{ VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };

    VkPipelineInputAssemblyStateCreateInfo inputAssembly{ VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO };
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineRasterizationStateCreateInfo rasterizer{ VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO };
    rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
    rasterizer.cullMode    = VK_CULL_MODE_NONE;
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
    

    VkPipelineColorBlendStateCreateInfo colorBlending{ VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO };
    colorBlending.attachmentCount = 1;
    colorBlending.pAttachments    = &colorBlend;

    VkPipelineViewportStateCreateInfo viewportState{ VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO };
    viewportState.viewportCount = 1;
    viewportState.scissorCount  = 1;

    VkDynamicState dynStates[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
    VkPipelineDynamicStateCreateInfo dynamicInfo{ VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO };
    dynamicInfo.dynamicStateCount = 2;
    dynamicInfo.pDynamicStates    = dynStates;

    VkPipelineRenderingCreateInfo renderingInfo{ VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO };
    renderingInfo.colorAttachmentCount    = 1;
    renderingInfo.pColorAttachmentFormats = &ctx.CurrentSwapchain.ImageFormat;

    VkGraphicsPipelineCreateInfo pipelineInfo{ VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO };
    pipelineInfo.pNext               = &renderingInfo;
    pipelineInfo.stageCount          = 2;
    pipelineInfo.pStages             = shaderStages;
    pipelineInfo.pVertexInputState   = &vertexInput;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pRasterizationState = &rasterizer;
    pipelineInfo.pMultisampleState   = &multisampling;
    pipelineInfo.pColorBlendState    = &colorBlending;
    pipelineInfo.pViewportState      = &viewportState;
    pipelineInfo.pDynamicState       = &dynamicInfo;
    pipelineInfo.layout              = ctx.WarpPipelineLayout;

    if (VK_OK(vkCreateGraphicsPipelines(dev.Device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &ctx.WarpPipeline))) {
        VkPipeline p = ctx.WarpPipeline;
        VkDevice   d = dev.Device;
        ctx.Deletions.PushFunction([d, p]() { vkDestroyPipeline(d, p, nullptr); });
    }

    vkDestroyShaderModule(dev.Device, vertModule, nullptr);
    vkDestroyShaderModule(dev.Device, fragModule, nullptr);
}

void CreateSampler_(Renderer::PresentContext& ctx, Renderer::DeviceContext& dev) {
    VkSamplerCreateInfo samplerInfo{ VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };
    samplerInfo.magFilter     = VK_FILTER_LINEAR;
    samplerInfo.minFilter     = VK_FILTER_LINEAR;
    samplerInfo.addressModeU  = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeV  = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeW  = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.mipmapMode    = VK_SAMPLER_MIPMAP_MODE_LINEAR;

    if (VK_OK(vkCreateSampler(dev.Device, &samplerInfo, nullptr, &ctx.Sampler))) {
        VkSampler s = ctx.Sampler;
        VkDevice  d = dev.Device;
        ctx.Deletions.PushFunction([d, s]() { vkDestroySampler(d, s, nullptr); });
    }
}


void DestroySwapchain_(Renderer::PresentContext& ctx, Renderer::DeviceContext& dev) {
    for (auto view : ctx.CurrentSwapchain.ImageViews)
        vkDestroyImageView(dev.Device, view, nullptr);
    ctx.CurrentSwapchain.ImageViews.clear();

    if (ctx.CurrentSwapchain.Swapchain != VK_NULL_HANDLE) {
        vkDestroySwapchainKHR(dev.Device, ctx.CurrentSwapchain.Swapchain, nullptr);
        ctx.CurrentSwapchain.Swapchain = VK_NULL_HANDLE;
    }
}

} // anonymous namespace


namespace Renderer {namespace Present {
// ---------------------------------------------------------------------------
// Public API — Init / Destroy
// ---------------------------------------------------------------------------

void InitContext(PresentContext& ctx, DeviceContext& dev) {
    ctx.Queue = dev.PresentQueue;  

    Renderer::InitImmediateContext(ctx.Immediate, dev, dev.PresentQueue, dev.QueueFamilies.GraphicsFamily.value());     
    ctx.Deletions.PushFunction([&ctx, &dev]() {
        Renderer::DestroyImmediateContext(ctx.Immediate, dev);
    });

    CreateSwapchain_(ctx, dev);
    CreateCommandPool_(ctx, dev); 

    CreateSubmitContext_(ctx,dev);  
    CreateSwapchainSyncObjects_(ctx,dev);



    CreateWarpDescriptorInfrastructure_(ctx, dev);
    CreateWarpPipeline_(ctx, dev);
    CreateSampler_(ctx, dev);  


    // Create the present thread timeline semaphore.
    // This chains every present submit in order, preventing out-of-order display.
    // Starts at 0 — the first submit will wait on 0 (already satisfied) and signal 1.
    VkSemaphoreTypeCreateInfo typeInfo{ VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO };
    typeInfo.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
    typeInfo.initialValue  = 0;
    VkSemaphoreCreateInfo semInfo{ VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
    semInfo.pNext = &typeInfo;
    vkCreateSemaphore(dev.Device, &semInfo, nullptr, &ctx.PresentTimeline);
    LOG("PresentTimeline semaphore: 0x{:x}", (uint64_t)ctx.PresentTimeline);

}

void DestroyContext(PresentContext& ctx, DeviceContext& dev) {
    LOG("DestroyContext Present"); 

    
    // Destroy the present timeline semaphore
    if (ctx.PresentTimeline != VK_NULL_HANDLE) {
        vkDestroySemaphore(dev.Device, ctx.PresentTimeline, nullptr);
        ctx.PresentTimeline = VK_NULL_HANDLE;
    }


    DestroySwapchain_(ctx, dev);
    DestroySwapchainSyncObjects_(ctx,dev);
    DestroySubmitContext_(ctx,dev);
    ctx.Deletions.Flush();
}

void RecreateSwapchain(PresentContext& ctx, DeviceContext& dev) {
    CreateSwapchain_(ctx, dev); 
}   

void DestroyPendingSwapchain(PresentContext& ctx, DeviceContext& dev) {
    auto& swapchain = ctx.CurrentSwapchain;
    if (swapchain.PendingDestroySwapchain != VK_NULL_HANDLE) {

        // Wait on all composite fences before destroying the old swapchain.
        // With multiple frames in flight, any of them may still be referencing
        // old swapchain images. This guarantees all in-flight composites are done.
        std::vector<VkFence> fences;
        for (auto& sc : ctx.SubmitContexts)
            fences.push_back(sc.CompositeFinishedFence);
        vkWaitForFences(dev.Device, (uint32_t)fences.size(), fences.data(), VK_TRUE, UINT64_MAX);

        for (auto view : swapchain.PendingDestroyImageViews)
            vkDestroyImageView(dev.Device, view, nullptr);
        swapchain.PendingDestroyImageViews.clear();
        vkDestroySwapchainKHR(dev.Device, swapchain.PendingDestroySwapchain, nullptr);
        swapchain.PendingDestroySwapchain = VK_NULL_HANDLE;
    }
}
// ---------------------------------------------------------------------------
// Public API — Present loop operations
// ---------------------------------------------------------------------------  


VkResult AcquireNextFrame(
    PresentContext& ctx,
    DeviceContext& dev,
    uint32_t* outSwapchainIndex,
    VkSemaphore signalSemaphore)
{    

    VkResult result = vkAcquireNextImageKHR(
        dev.Device, ctx.CurrentSwapchain.Swapchain, UINT64_MAX,
        signalSemaphore, VK_NULL_HANDLE,
        outSwapchainIndex);

    if (result == VK_ERROR_OUT_OF_DATE_KHR) {
        ctx.bNeedsResize.store(true, std::memory_order_release);
    }

    return result;
}

void BeginWarpPass(
    PresentContext& ctx,
    VkCommandBuffer cmd,
    uint32_t swapchainIndex)
{
    Renderer::TransitionImageLayout(cmd,
        ctx.CurrentSwapchain.Images[swapchainIndex],
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

    VkRenderingAttachmentInfo colorAttachment{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
    colorAttachment.imageView   = ctx.CurrentSwapchain.ImageViews[swapchainIndex];
    colorAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colorAttachment.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colorAttachment.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    colorAttachment.clearValue  = { 0.0f, 0.0f, 0.0f, 1.0f };

    VkRenderingInfo renderInfo{ VK_STRUCTURE_TYPE_RENDERING_INFO, nullptr, 0,
        { {0, 0}, ctx.CurrentSwapchain.Extent }, 1, 0, 1, &colorAttachment };
    vkCmdBeginRendering(cmd, &renderInfo);

    VkViewport viewport{ 0.0f, 0.0f,
        (float)ctx.CurrentSwapchain.Extent.width, (float)ctx.CurrentSwapchain.Extent.height,
        0.0f, 1.0f };
    vkCmdSetViewport(cmd, 0, 1, &viewport);

    VkRect2D scissor{ {0, 0}, ctx.CurrentSwapchain.Extent };
    vkCmdSetScissor(cmd, 0, 1, &scissor);
}

void DrawWarpQuad(
    PresentContext& ctx,
    VkCommandBuffer cmd,
    VkDescriptorSet warpSet,
    const WarpPushConstant& pc)
{
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, ctx.WarpPipeline);

    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
        ctx.WarpPipelineLayout, 0, 1, &warpSet, 0, nullptr);
    vkCmdPushConstants(cmd, ctx.WarpPipelineLayout,
        VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(WarpPushConstant), &pc);
    vkCmdDraw(cmd, 3, 1, 0, 0);
}

void EndWarpPass(
    PresentContext& ctx,
    VkCommandBuffer cmd,
    uint32_t swapchainIndex)
{
    vkCmdEndRendering(cmd);
    Renderer::TransitionImageLayout(cmd,
        ctx.CurrentSwapchain.Images[swapchainIndex],
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
}

void Submit(
    PresentContext& ctx,
    DeviceContext& dev,
    VkCommandBuffer cmd,
    const std::vector<VkSemaphore>& waitSems,
    const std::vector<uint64_t>& waitValues,
    VkSemaphore signalBinarySem,
    VkFence signalFence,
    const std::vector<VkSemaphore>& signalTimelineSems,
    const std::vector<uint64_t>& signalTimelineValues)
{
    uint32_t waitCount = static_cast<uint32_t>(waitSems.size());

    // Signal list: binary semaphore first, then timeline semaphores
    std::vector<VkSemaphore> signalSems   = { signalBinarySem };
    std::vector<uint64_t>    signalValues = { 0 };
    for (int i = 0; i < (int)signalTimelineSems.size(); i++) {
        signalSems.push_back(signalTimelineSems[i]);
        signalValues.push_back(signalTimelineValues[i]);
    }

    VkTimelineSemaphoreSubmitInfo timelineInfo{ VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO };
    timelineInfo.waitSemaphoreValueCount   = waitCount;
    timelineInfo.pWaitSemaphoreValues      = waitValues.data();
    timelineInfo.signalSemaphoreValueCount = (uint32_t)signalSems.size();
    timelineInfo.pSignalSemaphoreValues    = signalValues.data();

    std::vector<VkPipelineStageFlags> waitStages(waitCount, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);

    VkSubmitInfo submitInfo{ VK_STRUCTURE_TYPE_SUBMIT_INFO };
    submitInfo.pNext                = &timelineInfo;
    submitInfo.waitSemaphoreCount   = waitCount;
    submitInfo.pWaitSemaphores      = waitSems.data();
    submitInfo.pWaitDstStageMask    = waitStages.data();
    submitInfo.commandBufferCount   = 1;
    submitInfo.pCommandBuffers      = &cmd;
    submitInfo.signalSemaphoreCount = (uint32_t)signalSems.size();
    submitInfo.pSignalSemaphores    = signalSems.data();

    vkQueueSubmit(dev.PresentQueue, 1, &submitInfo, signalFence);
}

void PresentFrame(
    PresentContext& ctx,
    DeviceContext& dev,
    uint32_t swapchainIndex,
    VkSemaphore waitSem,
    VkFence presentFence)
{
    VkSwapchainPresentFenceInfoEXT fenceInfo{ VK_STRUCTURE_TYPE_SWAPCHAIN_PRESENT_FENCE_INFO_EXT };
    fenceInfo.swapchainCount = 1;
    fenceInfo.pFences        = &presentFence;

    VkPresentInfoKHR presentInfo{ VK_STRUCTURE_TYPE_PRESENT_INFO_KHR };
    presentInfo.pNext              = &fenceInfo;
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores    = &waitSem;
    presentInfo.swapchainCount     = 1;
    presentInfo.pSwapchains        = &ctx.CurrentSwapchain.Swapchain;
    presentInfo.pImageIndices      = &swapchainIndex;

    VkResult result = vkQueuePresentKHR(ctx.Queue, &presentInfo);
    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR) {
        ctx.bNeedsResize.store(true, std::memory_order_release);
    }
}

void ResizeRenderedFrame(PresentContext& ctx, DeviceContext& dev, RenderedFrameData* renderedFrame) { 

    uint32_t width  = ctx.CurrentSwapchain.Extent.width;
    uint32_t height = ctx.CurrentSwapchain.Extent.height;
    
    bool needsResize = renderedFrame->Frame.Extent.width  != width  ||
                       renderedFrame->Frame.Extent.height != height; 
            
    if (needsResize) {
        VkFormat format = renderedFrame->Frame.Format;
        DeallocateImage(dev, renderedFrame->Frame);
        // Allocate at 120% to avoid frequent resizes
        uint32_t newWidth  = std::max((uint32_t)1, (uint32_t)(width ));
        uint32_t newHeight = std::max((uint32_t)1, (uint32_t)(height));
        VkExtent3D newExtent = { newWidth, newHeight, 1 };
        VkImageUsageFlags usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
        renderedFrame->Frame = AllocateImage(dev, newExtent, format, usage);  
        VkDescriptorImageInfo sceneInfo{};
        sceneInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        sceneInfo.imageView   = renderedFrame->Frame.ImageView;
        sceneInfo.sampler     = ctx.Sampler;
        VkWriteDescriptorSet sceneWrite{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
        sceneWrite.dstSet          = renderedFrame->WarpDescriptorSet;
        sceneWrite.dstBinding      = 0;
        sceneWrite.descriptorCount = 1;
        sceneWrite.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        sceneWrite.pImageInfo      = &sceneInfo;
        vkUpdateDescriptorSets(dev.Device, 1, &sceneWrite, 0, nullptr);
    }
}


}} // end namespace Renderer::Present