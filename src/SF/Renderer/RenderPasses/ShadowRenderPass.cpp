
#include "SF/Renderer/RenderPasses/ShadowRenderPass.h" 
#include "SF/Contexts/RenderContext.h"
#include "SF/Contexts/DeviceContext.h"  
#include <volk.h>

#include "SF/Renderer/PipelineCommon.h"  
#include "SF/Renderer/RenderUtils.h"
#include "SF/Renderer/ShaderUtils.h"  

namespace SF {


 // MainRenderPass.cpp




void ShadowRenderPass::Init(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev, uint32_t frameCount)
{
    ShadowMaps.resize(frameCount);
    for (auto& shadow : ShadowMaps)
        shadow = Renderer::AllocateDepthImage(dev, { Resolution, Resolution, 1 }, VK_FORMAT_D32_SFLOAT);
}


void ShadowRenderPass::Destroy(Renderer::DeviceContext& dev)
{
    for (auto& shadow : ShadowMaps)
        if (shadow.Image != VK_NULL_HANDLE)
            Renderer::DeallocateImage(dev, shadow);
    ShadowMaps.clear();
    RenderPass::Destroy(dev); // destroys pipelines
}


void ShadowRenderPass::Record(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev,
                              Renderer::FrameContext* frame, uint32_t frameContextIndex,
                              uint32_t& commandOffset)
{
    Renderer::AllocatedImage& shadow = ShadowMaps[frameContextIndex];

    // Transition shadow map to depth attachment for writing
    Renderer::TransitionImageLayout(frame->CommandBuffer, shadow.Image,
        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);

    VkRenderingAttachmentInfo depthAttachment{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
    depthAttachment.imageView               = shadow.ImageView;
    depthAttachment.imageLayout             = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    depthAttachment.loadOp                  = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depthAttachment.storeOp                 = VK_ATTACHMENT_STORE_OP_STORE;
    depthAttachment.clearValue.depthStencil = { 1.0f, 0 };

    VkRenderingInfo renderInfo{ VK_STRUCTURE_TYPE_RENDERING_INFO };
    renderInfo.renderArea           = { {0, 0}, { Resolution, Resolution } };
    renderInfo.layerCount           = 1;
    renderInfo.colorAttachmentCount = 0;
    renderInfo.pColorAttachments    = nullptr;
    renderInfo.pDepthAttachment     = &depthAttachment;

    vkCmdBeginRendering(frame->CommandBuffer, &renderInfo);

    VkViewport viewport{};
    viewport.x        = 0.0f;
    viewport.y        = 0.0f;
    viewport.width    = (float)Resolution;
    viewport.height   = (float)Resolution;
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(frame->CommandBuffer, 0, 1, &viewport);

    VkRect2D scissor{ {0, 0}, { Resolution, Resolution } };
    vkCmdSetScissor(frame->CommandBuffer, 0, 1, &scissor);

    RecordDrawCalls(ctx, dev, frame, frameContextIndex, commandOffset);

    vkCmdEndRendering(frame->CommandBuffer);

    // Transition shadow map to shader read — ready for main pass
    Renderer::TransitionImageLayout(frame->CommandBuffer, shadow.Image,
        VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
}

void ShadowRenderPass::Resize(Renderer::RenderContext& ctx,
            Renderer::DeviceContext& dev,
            uint32_t frameContextIndex,
            uint32_t width, uint32_t height){   


    auto currentShadowImage = ShadowMaps[frameContextIndex];
    bool shadowNeedsResize = currentShadowImage.Extent.width  != Resolution ||
                             currentShadowImage.Extent.height != Resolution; 
    VkExtent3D extent = { Resolution, Resolution, 1 };
 

    if (shadowNeedsResize) {    
        DeallocateImage(dev, currentShadowImage);
        currentShadowImage = AllocateDepthImage(dev, extent, VK_FORMAT_D32_SFLOAT);
    }  
}   



// ShadowRenderPass::BuildPipeline
PipelineInfo ShadowRenderPass::BuildPipeline(Renderer::RenderContext& ctx,
                                             Renderer::DeviceContext& dev,
                                             uint32_t pipelineID)
{
    // Shadow pass only uses vertex type — depth only, no fragment shader
    VertexType vertexType = (VertexType)pipelineID; // pipeline key IS the vertex type for shadow pass

    VkShaderModule vert = Renderer::LoadShader(dev.Device,
        GetVertexShader(vertexType),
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
    rasterizer.cullMode    = VK_CULL_MODE_FRONT_BIT; // front face culling for shadow maps reduces peter panning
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
    renderingInfo.colorAttachmentCount    = 0;       // depth only
    renderingInfo.pColorAttachmentFormats = nullptr;
    renderingInfo.depthAttachmentFormat   = depthFormat;

    // No color blend state needed for depth only pass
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
