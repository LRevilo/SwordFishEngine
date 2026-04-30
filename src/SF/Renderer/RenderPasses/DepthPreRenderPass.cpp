
#include "SF/Renderer/RenderPasses/DepthPreRenderPass.h"
#include "SF/Contexts/RenderContext.h"
#include "SF/Contexts/DeviceContext.h"
#include <volk.h>

#include "SF/Renderer/PipelineCommon.h"
#include "SF/Renderer/RenderUtils.h"
#include "SF/Renderer/ShaderUtils.h"  

#include "SF/Core/Log.h"

namespace SF {

void DepthPreRenderPass::Init(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev, uint32_t frameCount)
{
    DepthImages.resize(frameCount);
    // Images allocated lazily on first Resize call
}



void DepthPreRenderPass::Destroy(Renderer::DeviceContext& dev)
{
    for (auto& depth : DepthImages)
        if (depth.Image != VK_NULL_HANDLE)
            Renderer::DeallocateImage(dev, depth);
    DepthImages.clear();
    RenderPass::Destroy(dev); // destroys pipelines

}


void DepthPreRenderPass::Record(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev,
                                Renderer::FrameContext* frame, uint32_t frameContextIndex,
                                uint32_t& commandOffset)
{
    Renderer::AllocatedImage& depth = DepthImages[frameContextIndex];

    if (ColorOutput && 
        (depth.Extent.width != ColorOutput->Extent.width || 
         depth.Extent.height != ColorOutput->Extent.height))
    {
        Renderer::DeallocateImage(dev, depth);
        depth = Renderer::AllocateDepthImage(dev, ColorOutput->Extent, VK_FORMAT_D32_SFLOAT);
    }

    Renderer::TransitionImageLayout(frame->CommandBuffer, depth.Image,
        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);

    VkRenderingAttachmentInfo depthAttachment{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
    depthAttachment.imageView               = depth.ImageView;
    depthAttachment.imageLayout             = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    depthAttachment.loadOp                  = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depthAttachment.storeOp                 = VK_ATTACHMENT_STORE_OP_STORE;
    depthAttachment.clearValue.depthStencil = { 1.0f, 0 };

    VkRenderingInfo renderInfo{ VK_STRUCTURE_TYPE_RENDERING_INFO };
    renderInfo.renderArea           = { {0, 0}, { depth.Extent.width, depth.Extent.height } };
    renderInfo.layerCount           = 1;
    renderInfo.colorAttachmentCount = 0;
    renderInfo.pColorAttachments    = nullptr;
    renderInfo.pDepthAttachment     = &depthAttachment;

    vkCmdBeginRendering(frame->CommandBuffer, &renderInfo);

    VkViewport viewport{};
    viewport.x        = 0.0f;
    viewport.y        = (float)depth.Extent.height;
    viewport.width    = (float)depth.Extent.width;
    viewport.height   = -(float)depth.Extent.height;
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(frame->CommandBuffer, 0, 1, &viewport);

    VkRect2D scissor{ {0, 0}, { depth.Extent.width, depth.Extent.height } };
    vkCmdSetScissor(frame->CommandBuffer, 0, 1, &scissor);

    RecordDrawCalls(ctx, dev, frame, frameContextIndex, commandOffset);

    vkCmdEndRendering(frame->CommandBuffer);

    Renderer::TransitionImageLayout(frame->CommandBuffer, depth.Image,
        VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL);
}


void DepthPreRenderPass::Resize(Renderer::RenderContext& ctx,
            Renderer::DeviceContext& dev,
            uint32_t frameContextIndex,
            uint32_t width, uint32_t height){   


} 


// DepthPreRenderPass::BuildPipeline
PipelineInfo DepthPreRenderPass::BuildPipeline(Renderer::RenderContext& ctx,
                                               Renderer::DeviceContext& dev,
                                               uint32_t pipelineID)
{
    // Depth pre-pass only uses vertex type — depth only, no fragment shader
    VertexType vertexType = (VertexType)ObjectHeader::VertexType(pipelineID);

    LOG("[DepthPrePass] BuildPipeline: pipelineID=0x{:08x} vertexType={} define={}", 
        pipelineID, (uint32_t)vertexType, GetVertexDefine(vertexType));
    
    VkShaderModule vert = Renderer::LoadShader(dev.Device,
        "Engine/shaders/depth.vert",
        shaderc_glsl_vertex_shader,
        {{ GetVertexDefine(vertexType), "" }});

    VkPipelineShaderStageCreateInfo stage{};
    stage = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO };
    stage.stage  = VK_SHADER_STAGE_VERTEX_BIT;
    stage.module = vert;
    stage.pName  = "main";

    VkPipelineVertexInputStateCreateInfo vertexInput{ VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };

    VkPipelineInputAssemblyStateCreateInfo inputAssembly{ VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO };
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineRasterizationStateCreateInfo rasterizer{ VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO };
    rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
    rasterizer.cullMode    = VK_CULL_MODE_BACK_BIT;
    rasterizer.frontFace   = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rasterizer.lineWidth   = 1.0f;

    VkPipelineMultisampleStateCreateInfo multisampling{ VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO };
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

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
    renderingInfo.colorAttachmentCount    = 0;
    renderingInfo.pColorAttachmentFormats = nullptr;
    renderingInfo.depthAttachmentFormat   = depthFormat;

    VkPipelineColorBlendStateCreateInfo blending{ VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO };
    blending.attachmentCount = 0;
    blending.pAttachments    = nullptr;

    VkGraphicsPipelineCreateInfo pipelineInfo{ VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO };
    pipelineInfo.pNext               = &renderingInfo;
    pipelineInfo.stageCount          = 1;
    pipelineInfo.pStages             = &stage;
    pipelineInfo.pVertexInputState   = &vertexInput;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pViewportState      = &viewportState;
    pipelineInfo.pRasterizationState = &rasterizer;
    pipelineInfo.pMultisampleState   = &multisampling;
    pipelineInfo.pColorBlendState    = &blending;
    pipelineInfo.pDepthStencilState  = &depthStencil;
    pipelineInfo.pDynamicState       = &dynamicInfo;
    pipelineInfo.layout              = ctx.Bindless.PipelineLayout;

    VkPipeline pipeline;
    vkCreateGraphicsPipelines(dev.Device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline);

    vkDestroyShaderModule(dev.Device, vert, nullptr);

    return { (uint64_t)pipeline };
}

} // namespace SF
