#include "SF/Renderer/RenderPasses/SkyboxRenderPass.h"
#include "SF/Contexts/RenderContext.h"
#include "SF/Contexts/DeviceContext.h"
#include "SF/Renderer/RenderUtils.h"
#include "SF/Renderer/ShaderUtils.h"
#include <volk.h>

namespace SF {

void SkyboxRenderPass::Init(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev)
{
    VkShaderModule vert = Renderer::LoadShader(dev.Device,
        "Engine/shaders/skybox.vert",
        shaderc_glsl_vertex_shader,
        {});

    VkShaderModule frag = Renderer::LoadShader(dev.Device,
        "Engine/shaders/skybox.frag",
        shaderc_glsl_fragment_shader,
        {});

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
    rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
    rasterizer.cullMode    = VK_CULL_MODE_NONE;
    rasterizer.frontFace   = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rasterizer.lineWidth   = 1.0f;

    VkPipelineMultisampleStateCreateInfo multisampling{ VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO };
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineColorBlendAttachmentState colorBlend{};
    colorBlend.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                                VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    colorBlend.blendEnable = VK_FALSE;

    VkPipelineColorBlendStateCreateInfo blending{ VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO };
    blending.attachmentCount = 1;
    blending.pAttachments    = &colorBlend;

    VkPipelineDepthStencilStateCreateInfo depthStencil{ VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO };
    depthStencil.depthTestEnable  = VK_TRUE;
    //depthStencil.depthTestEnable  = VK_FALSE;
    depthStencil.depthWriteEnable = VK_FALSE;
    depthStencil.depthCompareOp   = VK_COMPARE_OP_LESS_OR_EQUAL;

    VkDynamicState dynStates[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
    VkPipelineDynamicStateCreateInfo dynamicInfo{ VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO };
    dynamicInfo.dynamicStateCount = 2;
    dynamicInfo.pDynamicStates    = dynStates;

    VkPipelineViewportStateCreateInfo viewportState{ VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO };
    viewportState.viewportCount = 1;
    viewportState.scissorCount  = 1;

    VkPipelineRenderingCreateInfo renderingInfo{ VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO };
    renderingInfo.colorAttachmentCount    = 1;
    renderingInfo.pColorAttachmentFormats = &ctx.SwapchainImageFormat;
    renderingInfo.depthAttachmentFormat = VK_FORMAT_D32_SFLOAT;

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

    Pipeline = { (uint64_t)pipeline };
}

void SkyboxRenderPass::Record(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev,
                        Renderer::FrameContext* frame, uint32_t frameContextIndex,
                        uint32_t& commandOffset)
{   
    
    if (SkyboxTextureID == INVALID_ID) return;
    if (!ColorOutput) return;
    if (!DepthOutput) return;

    VkRenderingAttachmentInfo colorAttachment{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
    colorAttachment.imageView   = ColorOutput->ImageView;
    colorAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colorAttachment.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    colorAttachment.loadOp     = VK_ATTACHMENT_LOAD_OP_LOAD;
    colorAttachment.clearValue = {}; // not needed anymore


    VkRenderingAttachmentInfo depthAttachment{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
    depthAttachment.imageView   = DepthOutput->ImageView;
    depthAttachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL;
    depthAttachment.loadOp      = VK_ATTACHMENT_LOAD_OP_LOAD;
    depthAttachment.storeOp     = VK_ATTACHMENT_STORE_OP_DONT_CARE;


    VkRenderingInfo renderInfo{ VK_STRUCTURE_TYPE_RENDERING_INFO };
    renderInfo.renderArea           = { {0, 0}, { ColorOutput->Extent.width, ColorOutput->Extent.height } };
    renderInfo.layerCount           = 1;
    renderInfo.colorAttachmentCount = 1;
    renderInfo.pColorAttachments    = &colorAttachment;
    renderInfo.pDepthAttachment = &depthAttachment;


Renderer::TransitionImageLayout(frame->CommandBuffer,
    DepthOutput->Image,
    VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
    VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL);

    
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

    vkCmdBindPipeline(frame->CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
        (VkPipeline)Pipeline.Handle);


    vkCmdDraw(frame->CommandBuffer, 3, 1, 0, 0);

    vkCmdEndRendering(frame->CommandBuffer);
}

void SkyboxRenderPass::Destroy(Renderer::DeviceContext& dev)
{
    if (Pipeline.Handle)
    {
        vkDestroyPipeline(dev.Device, (VkPipeline)Pipeline.Handle, nullptr);
        Pipeline.Handle = 0;
    }
}

} // namespace SF