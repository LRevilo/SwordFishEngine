// MainRenderPass.cpp
#include "SF/Renderer/RenderPasses/MainRenderPass.h"
#include "SF/Contexts/RenderContext.h"
#include "SF/Contexts/DeviceContext.h" 
#include <volk.h> 

#include "SF/Renderer/PipelineCommon.h"
#include "SF/Renderer/RenderUtils.h"
#include "SF/Renderer/ShaderUtils.h"

#include "SF/Core/Log.h"

namespace SF {


void MainRenderPass::Init(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev, uint32_t frameCount)
{   

    DepthImages.resize(frameCount);  

    uint32_t width  = ctx.TargetWidth.load(std::memory_order_acquire);
    uint32_t height = ctx.TargetHeight.load(std::memory_order_acquire);
    VkExtent3D extent = { std::max(width, 1u), std::max(height, 1u), 1 };  

    for (uint32_t i = 0; i < frameCount; i++) {
        DepthImages[i] = Renderer::AllocateDepthImage(dev, extent, VK_FORMAT_D32_SFLOAT);
    }

}


void MainRenderPass::Destroy(Renderer::DeviceContext& dev)
{
    for (auto& depth : DepthImages)
        if (depth.Image != VK_NULL_HANDLE)
            Renderer::DeallocateImage(dev, depth);
    DepthImages.clear();
    RenderPass::Destroy(dev); // destroys pipelines
}



void MainRenderPass::Record(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev,
                            Renderer::FrameContext* frame, uint32_t frameContextIndex,
                            uint32_t& commandOffset)
{
    // Use depth pre-pass image if available, otherwise own depth image
    bool hasDepthPrePass = DepthPrePassImages != nullptr;
    Renderer::AllocatedImage& depth = hasDepthPrePass 
        ? (*DepthPrePassImages)[frameContextIndex]
        : DepthImages[frameContextIndex];

    // Only resize own depth image — depth pre-pass manages its own
    if (!hasDepthPrePass)
    {
        if (depth.Extent.width != ColorOutput->Extent.width || 
            depth.Extent.height != ColorOutput->Extent.height)
        {
            Renderer::DeallocateImage(dev, depth);
            depth = Renderer::AllocateDepthImage(dev, ColorOutput->Extent, VK_FORMAT_D32_SFLOAT);
        }
        Renderer::TransitionImageLayout(frame->CommandBuffer, depth.Image,
            VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
    }
    else
    {
        // Depth pre-pass already transitioned to DEPTH_READ_ONLY — transition to attachment for writing
        Renderer::TransitionImageLayout(frame->CommandBuffer, depth.Image,
            VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
    }

    VkRenderingAttachmentInfo colorAttachment{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
    colorAttachment.imageView   = ColorOutput->ImageView;
    colorAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colorAttachment.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colorAttachment.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    colorAttachment.clearValue  = { 0.1f, 0.1f, 0.2f, 1.0f };

    VkRenderingAttachmentInfo depthAttachment{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
    depthAttachment.imageView               = depth.ImageView;
    depthAttachment.imageLayout             = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    depthAttachment.loadOp                  = hasDepthPrePass ? VK_ATTACHMENT_LOAD_OP_LOAD : VK_ATTACHMENT_LOAD_OP_CLEAR;
    depthAttachment.storeOp                 = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depthAttachment.clearValue.depthStencil = { 1.0f, 0 };

    VkRenderingInfo renderInfo{ VK_STRUCTURE_TYPE_RENDERING_INFO };
    renderInfo.renderArea           = { {0, 0}, { ColorOutput->Extent.width, ColorOutput->Extent.height } };
    renderInfo.layerCount           = 1;
    renderInfo.colorAttachmentCount = 1;
    renderInfo.pColorAttachments    = &colorAttachment;
    renderInfo.pDepthAttachment     = &depthAttachment;

    vkCmdBeginRendering(frame->CommandBuffer, &renderInfo);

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

    RecordDrawCalls(ctx, dev, frame, frameContextIndex, commandOffset);

    vkCmdEndRendering(frame->CommandBuffer);
}


void MainRenderPass::Resize(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev,
                            uint32_t frameContextIndex, uint32_t width, uint32_t height)
{


}


PipelineInfo MainRenderPass::BuildPipeline(Renderer::RenderContext& ctx,
                                           Renderer::DeviceContext& dev,
                                           uint32_t pipelineID)
{   


    VertexType   vertexType    = (VertexType)  ObjectHeader::VertexType(pipelineID);
    MaterialType materialType  = (MaterialType)ObjectHeader::MaterialType(pipelineID);
    uint8_t      pipelineFlags =               ObjectHeader::PipelineFlags(pipelineID);  

    bool doubleSided = PipelineFlags::IsDoubleSided(pipelineFlags);
    BlendMode blendMode = PipelineFlags::GetBlendMode(pipelineFlags);
    bool wireframe      = PipelineFlags::IsWireframe(pipelineFlags);      




    LOG("[MainRenderPass] Building pipeline 0x{:08x} vertex={} material={} doubleSided={}",
    pipelineID, (uint32_t)vertexType, (uint32_t)materialType, doubleSided);

    std::vector<std::pair<std::string,std::string>> defines = {
    { GetVertexDefine(vertexType),   "" },
    { GetMaterialDefine(materialType), "" }, 
    };
    if (blendMode == BlendMode::Masked) defines.push_back({ "BLEND_MODE_MASKED", "" });


    VkShaderModule vert = Renderer::LoadShader(dev.Device,
        GetVertexShader(vertexType),
        shaderc_glsl_vertex_shader,
        defines);

    VkShaderModule frag = Renderer::LoadShader(dev.Device,
        GetMaterialShader(materialType),
        shaderc_glsl_fragment_shader,
        defines);

    VkPipelineShaderStageCreateInfo stages[2] = {};
    stages[0] = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO };
    stages[0].stage  = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vert;
    stages[0].pName  = "main";
    stages[1] = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO };
    stages[1].stage  = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = frag;
    stages[1].pName  = "main";

    VkPipelineVertexInputStateCreateInfo vertexInput{ VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };

    VkPipelineInputAssemblyStateCreateInfo inputAssembly{ VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO };
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineRasterizationStateCreateInfo rasterizer{ VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO };
    rasterizer.polygonMode = wireframe ? VK_POLYGON_MODE_LINE : VK_POLYGON_MODE_FILL;
    rasterizer.cullMode    = doubleSided ? VK_CULL_MODE_NONE : VK_CULL_MODE_BACK_BIT;
    rasterizer.frontFace   = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rasterizer.lineWidth   = 1.0f;
       // Rasterizer

    VkPipelineMultisampleStateCreateInfo multisampling{ VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO };
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineColorBlendAttachmentState colorBlend{};
    colorBlend.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                                VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

    colorBlend.blendEnable = (blendMode == BlendMode::Translucent || blendMode == BlendMode::Additive);
    if (blendMode == BlendMode::Translucent) {
        colorBlend.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
        colorBlend.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        colorBlend.colorBlendOp        = VK_BLEND_OP_ADD;
        colorBlend.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        colorBlend.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
        colorBlend.alphaBlendOp        = VK_BLEND_OP_ADD;
    }
    else if (blendMode == BlendMode::Additive) {
        colorBlend.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
        colorBlend.dstColorBlendFactor = VK_BLEND_FACTOR_ONE;
        colorBlend.colorBlendOp        = VK_BLEND_OP_ADD;
        colorBlend.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        colorBlend.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
        colorBlend.alphaBlendOp        = VK_BLEND_OP_ADD;   
    }



    VkPipelineColorBlendStateCreateInfo blending{ VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO };
    blending.attachmentCount = 1;
    blending.pAttachments    = &colorBlend;

    VkPipelineDepthStencilStateCreateInfo depthStencil{ VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO };
    depthStencil.depthTestEnable  = VK_TRUE;
    depthStencil.depthWriteEnable = VK_TRUE;   // turn off for pre pass
    depthStencil.depthCompareOp   = VK_COMPARE_OP_LESS_OR_EQUAL;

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
    pipelineInfo.pStages             = stages;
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
    vkDestroyShaderModule(dev.Device, frag, nullptr);

    return { (uint64_t)pipeline };
}

} // namespace SF
