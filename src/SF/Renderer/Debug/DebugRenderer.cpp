// DebugRenderer.cpp
#include "SF/Renderer/Debug/DebugRenderer.h"
#include "SF/Contexts/RenderContext.h"
#include "SF/Contexts/DeviceContext.h"
#include "SF/Renderer/RenderUtils.h"
#include "SF/Renderer/ShaderUtils.h"
#include "SF/Core/Log.h"

namespace SF {

void DebugRenderer::Init(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev)
{   
    int frameCount = ctx.FrameContextCount; 
    AABBBuffers.resize(frameCount);
    for (uint32_t i = 0; i < frameCount; i++)
    {
        VmaAllocationCreateInfo vmaAllocInfo{};
        vmaAllocInfo.usage = VMA_MEMORY_USAGE_CPU_TO_GPU;
        vmaAllocInfo.flags = VMA_ALLOCATION_CREATE_MAPPED_BIT;

        VkBufferCreateInfo bufferInfo{ VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
        bufferInfo.size  = sizeof(AABBPushConstant) * MaxAABBCount;
        bufferInfo.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
                           VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;

        VmaAllocationInfo vmaInfo{};
        vmaCreateBuffer(dev.Allocator, &bufferInfo, &vmaAllocInfo,
            &AABBBuffers[i].Buffer, &AABBBuffers[i].Allocation, &vmaInfo);
        AABBBuffers[i].pMappedData = vmaInfo.pMappedData;
        AABBBuffers[i].Size        = bufferInfo.size;
    }

    BuildAABBPipeline(ctx, dev);
}

void DebugRenderer::Destroy(Renderer::DeviceContext& dev)
{   

    for (auto& buffer : AABBBuffers)
        if (buffer.Buffer != VK_NULL_HANDLE)
            vmaDestroyBuffer(dev.Allocator, buffer.Buffer, buffer.Allocation);
    AABBBuffers.clear();


    if (AABBPipeline)
        vkDestroyPipeline(dev.Device, AABBPipeline, nullptr);
    if (AABBPipelineLayout)
        vkDestroyPipelineLayout(dev.Device, AABBPipelineLayout, nullptr); 
    
}

void DebugRenderer::RecordAABBs(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev,
                                Renderer::FrameContext* frame, uint32_t frameContextIndex,
                                const std::vector<AABBPushConstant>& aabbs)
{
    if (aabbs.empty()) return;
        // upload to current frame's SSBO
    memcpy(AABBBuffers[frameContextIndex].pMappedData,
           aabbs.data(),
           aabbs.size() * sizeof(AABBPushConstant));


    VkRenderingAttachmentInfo colorAttachment{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
    colorAttachment.imageView   = ColorOutput->ImageView;
    colorAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colorAttachment.loadOp      = VK_ATTACHMENT_LOAD_OP_LOAD;
    colorAttachment.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;

    VkRenderingAttachmentInfo depthAttachment{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
    depthAttachment.imageView   = DepthOutput->ImageView;
    depthAttachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    depthAttachment.loadOp      = VK_ATTACHMENT_LOAD_OP_LOAD;
    depthAttachment.storeOp     = VK_ATTACHMENT_STORE_OP_DONT_CARE;

    VkRenderingInfo renderInfo{ VK_STRUCTURE_TYPE_RENDERING_INFO };
    renderInfo.renderArea           = { {0, 0}, { ColorOutput->Extent.width, ColorOutput->Extent.height } };
    renderInfo.layerCount           = 1;
    renderInfo.colorAttachmentCount = 1;
    renderInfo.pColorAttachments    = &colorAttachment;
    renderInfo.pDepthAttachment     = &depthAttachment;

    vkCmdBeginRendering(frame->CommandBuffer, &renderInfo);

    vkCmdBindPipeline(frame->CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, AABBPipeline);

    vkCmdBindDescriptorSets(frame->CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
        AABBPipelineLayout, 0, 1, &ctx.Bindless.Set, 0, nullptr);
    vkCmdBindDescriptorSets(frame->CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
        AABBPipelineLayout, 1, 1, &ctx.Bindless.FrameDataSets[frameContextIndex], 0, nullptr);


    // get device address and push
    VkBufferDeviceAddressInfo addrInfo{ VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO };
    addrInfo.buffer = AABBBuffers[frameContextIndex].Buffer;
    VkDeviceAddress address = vkGetBufferDeviceAddress(dev.Device, &addrInfo);

    vkCmdPushConstants(frame->CommandBuffer, AABBPipelineLayout,
        VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(VkDeviceAddress), &address);

    VkViewport viewport{};
    viewport.x        = 0.0f;
    viewport.y        = (float)ColorOutput->Extent.height;
    viewport.width    = (float)ColorOutput->Extent.width;
    viewport.height   = -(float)ColorOutput->Extent.height;
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(frame->CommandBuffer, 0, 1, &viewport);

    VkRect2D scissor{ {0, 0}, { ColorOutput->Extent.width, ColorOutput->Extent.height } };
    vkCmdSetScissor(frame->CommandBuffer, 0, 1, &scissor);

    vkCmdDraw(frame->CommandBuffer, 24, (uint32_t)aabbs.size(), 0, 0);

    vkCmdEndRendering(frame->CommandBuffer);
}

void DebugRenderer::BuildAABBPipeline(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev)
{
    VkDescriptorSetLayout setLayouts[] = {
        ctx.Bindless.Layout,
        ctx.Bindless.FrameDataLayout
    };

    VkPushConstantRange pushRange{};
    pushRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
    pushRange.offset     = 0;
    pushRange.size       = sizeof(AABBPushConstant);

    VkPipelineLayoutCreateInfo layoutInfo{ VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
    layoutInfo.setLayoutCount         = 2;
    layoutInfo.pSetLayouts            = setLayouts;
    layoutInfo.pushConstantRangeCount = 1;
    layoutInfo.pPushConstantRanges    = &pushRange;

    vkCreatePipelineLayout(dev.Device, &layoutInfo, nullptr, &AABBPipelineLayout);

    VkShaderModule vert = Renderer::LoadShader(dev.Device, "Engine/shaders/debug/aabb.vert", shaderc_glsl_vertex_shader, {});
    VkShaderModule frag = Renderer::LoadShader(dev.Device, "Engine/shaders/debug/aabb.frag", shaderc_glsl_fragment_shader, {});

    VkPipelineShaderStageCreateInfo stages[2] = {};
    stages[0] = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO };
    stages[0].stage  = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vert;
    stages[0].pName  = "main";
    stages[1] = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO };
    stages[1].stage  = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = frag;
    stages[1].pName  = "main";

    VkPipelineVertexInputStateCreateInfo   vertexInput  { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
    VkPipelineInputAssemblyStateCreateInfo inputAssembly{ VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO };
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_LINE_LIST;

    VkPipelineRasterizationStateCreateInfo rasterizer{ VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO };
    rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
    rasterizer.cullMode    = VK_CULL_MODE_NONE;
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
    depthStencil.depthWriteEnable = VK_FALSE;
    depthStencil.depthCompareOp   = VK_COMPARE_OP_LESS_OR_EQUAL;

    VkDynamicState dynStates[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
    VkPipelineDynamicStateCreateInfo dynamicInfo{ VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO };
    dynamicInfo.dynamicStateCount = 2;
    dynamicInfo.pDynamicStates    = dynStates;

    VkPipelineViewportStateCreateInfo viewportState{ VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO };
    viewportState.viewportCount = 1;
    viewportState.scissorCount  = 1;

    VkFormat colorFormat = ctx.SwapchainImageFormat;
    VkFormat depthFormat = VK_FORMAT_D32_SFLOAT;

    VkPipelineRenderingCreateInfo renderingInfo{ VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO };
    renderingInfo.colorAttachmentCount    = 1;
    renderingInfo.pColorAttachmentFormats = &colorFormat;
    renderingInfo.depthAttachmentFormat   = depthFormat;

    VkGraphicsPipelineCreateInfo pipelineInfo{ VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO };
    pipelineInfo.pNext               = &renderingInfo;
    pipelineInfo.stageCount          = 2;
    pipelineInfo.pStages             = stages;
    pipelineInfo.pVertexInputState   = &vertexInput;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pViewportState      = &viewportState;
    pipelineInfo.pRasterizationState = &rasterizer;
    pipelineInfo.pMultisampleState   = &multisampling;
    pipelineInfo.pColorBlendState    = &blending;
    pipelineInfo.pDepthStencilState  = &depthStencil;
    pipelineInfo.pDynamicState       = &dynamicInfo;
    pipelineInfo.layout              = AABBPipelineLayout;

    vkCreateGraphicsPipelines(dev.Device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &AABBPipeline);

    vkDestroyShaderModule(dev.Device, vert, nullptr);
    vkDestroyShaderModule(dev.Device, frag, nullptr);
}

} // namespace SF
