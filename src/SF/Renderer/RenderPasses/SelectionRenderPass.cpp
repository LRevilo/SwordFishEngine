// SelectionRenderPass.cpp
#include "SF/Renderer/RenderPasses/SelectionRenderPass.h"
#include "SF/Contexts/RenderContext.h"
#include "SF/Contexts/DeviceContext.h" 

#include "SF/Renderer/RenderConstants.h"        

#include "SF/Renderer/RenderUtils.h"
#include "SF/Renderer/ShaderUtils.h"
#include "SF/Core/Log.h"

namespace SF {

void SelectionRenderPass::Init(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev, uint32_t frameCount)
{
    MaskImages.resize(frameCount);
    JFA_A.resize(frameCount);
    JFA_B.resize(frameCount);
    JFAFinalResults.resize(frameCount, nullptr);

    uint32_t width  = ctx.TargetWidth.load(std::memory_order_acquire);
    uint32_t height = ctx.TargetHeight.load(std::memory_order_acquire);
    VkExtent3D extent = { std::max(width, 1u), std::max(height, 1u), 1 };

    for (uint32_t i = 0; i < frameCount; i++)
    {
        // all three are RG16F — mask stores UV coords directly, not a boolean
        MaskImages[i] = Renderer::AllocateImage(dev, extent, VK_FORMAT_R16G16_SFLOAT,
            VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT);

        JFA_A[i] = Renderer::AllocateImage(dev, extent, VK_FORMAT_R16G16_SFLOAT,
            VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT);

        JFA_B[i] = Renderer::AllocateImage(dev, extent, VK_FORMAT_R16G16_SFLOAT,
            VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT);
    }
    LOG("BUILD JFA PIPELINE");
    BuildJFAPipeline(ctx, dev);
    LOG("BUILD COMPOSITE PIPELINE");
    BuildCompositePipeline(ctx, dev);


}

void SelectionRenderPass::Destroy(Renderer::DeviceContext& dev)
{
    for (uint32_t i = 0; i < MaskImages.size(); i++)
    {
        if (MaskImages[i].Image != VK_NULL_HANDLE) Renderer::DeallocateImage(dev, MaskImages[i]);
        if (JFA_A[i].Image     != VK_NULL_HANDLE) Renderer::DeallocateImage(dev, JFA_A[i]);
        if (JFA_B[i].Image     != VK_NULL_HANDLE) Renderer::DeallocateImage(dev, JFA_B[i]);
    }
    MaskImages.clear();
    JFA_A.clear();
    JFA_B.clear();    


    if (JFAPipeline.Handle)
        vkDestroyPipeline(dev.Device, (VkPipeline)JFAPipeline.Handle, nullptr);
    if (CompositePipeline.Handle)
        vkDestroyPipeline(dev.Device, (VkPipeline)CompositePipeline.Handle, nullptr);
    if (JFAPipelineLayout)
        vkDestroyPipelineLayout(dev.Device, JFAPipelineLayout, nullptr);
    if (CompositePipelineLayout)
        vkDestroyPipelineLayout(dev.Device, CompositePipelineLayout, nullptr);
    if (SeedPipelineLayout)
        vkDestroyPipelineLayout(dev.Device, SeedPipelineLayout, nullptr);

    if (JFASetLayout)       
        vkDestroyDescriptorSetLayout(dev.Device, JFASetLayout, nullptr);
    if (CompositeSetLayout) 
        vkDestroyDescriptorSetLayout(dev.Device, CompositeSetLayout, nullptr);
        
    RenderPass::Destroy(dev);
}

PipelineInfo SelectionRenderPass::BuildPipeline(Renderer::RenderContext& ctx,
                                                Renderer::DeviceContext& dev,
                                                uint32_t pipelineID)
{
    VertexType vertexType = (VertexType)ObjectHeader::VertexType(pipelineID);

    VkShaderModule vert = Renderer::LoadShader(dev.Device,
        "Engine/shaders/selection/seed.vert",
        shaderc_glsl_vertex_shader,
        {{ GetVertexDefine(vertexType), "" }});

    VkShaderModule frag = Renderer::LoadShader(dev.Device,
        "Engine/shaders/selection/seed.frag",
        shaderc_glsl_fragment_shader, {});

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
    colorBlend.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT;
    colorBlend.blendEnable    = VK_FALSE;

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

    // seed pass outputs RG16F — UV coordinates of each mesh pixel
    VkFormat maskFormat = VK_FORMAT_R16G16_SFLOAT;
    VkPipelineRenderingCreateInfo renderingInfo{ VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO };
    renderingInfo.colorAttachmentCount    = 1;
    renderingInfo.pColorAttachmentFormats = &maskFormat;

    // push constant for texel size — needed in seed.frag to compute UV from gl_FragCoord
    VkPushConstantRange pushRange{};
    pushRange.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    pushRange.offset     = 0;
    pushRange.size       = sizeof(float) * 2;

    // need a custom layout for seed pass — bindless sets + push constant
    VkDescriptorSetLayout setLayouts[] = {
        ctx.Bindless.Layout,
        ctx.Bindless.FrameDataLayout
    };
    VkPipelineLayoutCreateInfo seedLayoutInfo{ VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
    seedLayoutInfo.setLayoutCount         = 2;
    seedLayoutInfo.pSetLayouts            = setLayouts;
    seedLayoutInfo.pushConstantRangeCount = 1;
    seedLayoutInfo.pPushConstantRanges    = &pushRange;

    if (SeedPipelineLayout == VK_NULL_HANDLE)
        vkCreatePipelineLayout(dev.Device, &seedLayoutInfo, nullptr, &SeedPipelineLayout);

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
    pipelineInfo.layout              = SeedPipelineLayout;

    VkPipeline pipeline;
    vkCreateGraphicsPipelines(dev.Device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline);

    vkDestroyShaderModule(dev.Device, vert, nullptr);
    vkDestroyShaderModule(dev.Device, frag, nullptr);

    return { (uint64_t)pipeline };
}

void SelectionRenderPass::Record(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev,
                                 Renderer::FrameContext* frame, uint32_t frameContextIndex,
                                 uint32_t& commandOffset)
{
    // Skip entirely if nothing is selected
    bool hasInstances = false;
    for (auto& p : Instances)
        for (auto& g : p)
            if (!g.empty()) { hasInstances = true; break; }
    if (!hasInstances) return;
    
    // Resize if needed
    uint32_t width  = ColorOutput->Extent.width;
    uint32_t height = ColorOutput->Extent.height;
    VkExtent3D extent = { width, height, 1 };

    Renderer::AllocatedImage& mask = MaskImages[frameContextIndex];
    Renderer::AllocatedImage& jfaA = JFA_A[frameContextIndex];
    Renderer::AllocatedImage& jfaB = JFA_B[frameContextIndex];

    if (mask.Extent.width != width || mask.Extent.height != height)
    {
        Renderer::DeallocateImage(dev, mask);
        Renderer::DeallocateImage(dev, jfaA);
        Renderer::DeallocateImage(dev, jfaB);

        mask = Renderer::AllocateImage(dev, extent, VK_FORMAT_R16G16_SFLOAT,
            VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT);
        jfaA = Renderer::AllocateImage(dev, extent, VK_FORMAT_R16G16_SFLOAT,
            VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT);
        jfaB = Renderer::AllocateImage(dev, extent, VK_FORMAT_R16G16_SFLOAT,
            VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT);
    }

    

    RecordSeedPass(ctx, dev, frame, frameContextIndex, commandOffset);
    RecordJFAPasses(ctx, dev, frame, frameContextIndex);
    RecordComposite(ctx, dev, frame, frameContextIndex);
}

void SelectionRenderPass::RecordSeedPass(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev,
                                         Renderer::FrameContext* frame, uint32_t frameContextIndex,
                                         uint32_t& commandOffset)
{   


    Renderer::AllocatedImage& mask = MaskImages[frameContextIndex];

    Renderer::TransitionImageLayout(frame->CommandBuffer, mask.Image,
        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

    VkRenderingAttachmentInfo colorAttachment{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
    colorAttachment.imageView   = mask.ImageView;
    colorAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colorAttachment.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colorAttachment.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    colorAttachment.clearValue  = { -1.0f, -1.0f, 0.0f, 0.0f }; // -1 sentinel means no seed

    VkRenderingInfo renderInfo{ VK_STRUCTURE_TYPE_RENDERING_INFO };
    renderInfo.renderArea           = { {0, 0}, { mask.Extent.width, mask.Extent.height } };
    renderInfo.layerCount           = 1;
    renderInfo.colorAttachmentCount = 1;
    renderInfo.pColorAttachments    = &colorAttachment;

    vkCmdBeginRendering(frame->CommandBuffer, &renderInfo);

    VkViewport viewport{};
    viewport.x        = 0.0f;
    viewport.y        = (float)mask.Extent.height;
    viewport.width    = (float)mask.Extent.width;
    viewport.height   = -(float)mask.Extent.height;
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(frame->CommandBuffer, 0, 1, &viewport);

    VkRect2D scissor{ {0, 0}, { mask.Extent.width, mask.Extent.height } };
    vkCmdSetScissor(frame->CommandBuffer, 0, 1, &scissor);

    vkCmdBindIndexBuffer(frame->CommandBuffer,
        ctx.Bindless.GeometryIndexBuffer.Buffer, 0, VK_INDEX_TYPE_UINT32);

    vkCmdBindDescriptorSets(frame->CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
        SeedPipelineLayout, 0, 1, &ctx.Bindless.Set, 0, nullptr);
    vkCmdBindDescriptorSets(frame->CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
        SeedPipelineLayout, 1, 1, &ctx.Bindless.FrameDataSets[frameContextIndex], 0, nullptr);

    struct SeedPushConstants {
        float texelWidth;
        float texelHeight;
    } seedPC;
    seedPC.texelWidth  = 1.0f / (float)mask.Extent.width;
    seedPC.texelHeight = 1.0f / (float)mask.Extent.height;

    vkCmdPushConstants(frame->CommandBuffer, SeedPipelineLayout,
        VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(SeedPushConstants), &seedPC);

    RecordDrawCalls(ctx, dev, frame, frameContextIndex, commandOffset);

    vkCmdEndRendering(frame->CommandBuffer);

    Renderer::TransitionImageLayout(frame->CommandBuffer, mask.Image,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
}

void SelectionRenderPass::RecordJFAPasses(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev,
                                          Renderer::FrameContext* frame, uint32_t frameContextIndex)
{
    uint32_t width  = MaskImages[frameContextIndex].Extent.width;
    uint32_t height = MaskImages[frameContextIndex].Extent.height;
    uint32_t steps = (uint32_t)std::ceil(std::log2((float)std::max(width, height)));

    Renderer::AllocatedImage* src = &MaskImages[frameContextIndex];
    Renderer::AllocatedImage* dst = &JFA_A[frameContextIndex];
    Renderer::AllocatedImage* tmp = &JFA_B[frameContextIndex];

    for (uint32_t i = 0; i < steps; i++)
    {
        int32_t stepSize = 1 << (steps - 1 - i);

        Renderer::TransitionImageLayout(frame->CommandBuffer, dst->Image,
            VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

        VkRenderingAttachmentInfo colorAttachment{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
        colorAttachment.imageView   = dst->ImageView;
        colorAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        colorAttachment.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
        colorAttachment.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
        colorAttachment.clearValue  = { 0.0f, 0.0f, 0.0f, 0.0f };

        VkRenderingInfo renderInfo{ VK_STRUCTURE_TYPE_RENDERING_INFO };
        renderInfo.renderArea           = { {0, 0}, { width, height } };
        renderInfo.layerCount           = 1;
        renderInfo.colorAttachmentCount = 1;
        renderInfo.pColorAttachments    = &colorAttachment;

        vkCmdBeginRendering(frame->CommandBuffer, &renderInfo);

        vkCmdBindPipeline(frame->CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
            (VkPipeline)JFAPipeline.Handle);

        // push descriptor for source texture
        VkDescriptorImageInfo srcImageInfo{};
        srcImageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        srcImageInfo.imageView   = src->ImageView;
        srcImageInfo.sampler     = ctx.Bindless.Samplers[(uint32_t)SamplerType::LinearClamp];

        VkWriteDescriptorSet write{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
        write.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write.dstBinding      = 0;
        write.descriptorCount = 1;
        write.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        write.pImageInfo      = &srcImageInfo;

        vkCmdPushDescriptorSet(frame->CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
            JFAPipelineLayout, 0, 1, &write);

        struct JFAPushConstants {
            int32_t stepSize;
            float   texelWidth;
            float   texelHeight;
        } pc;
        pc.stepSize   = stepSize;
        pc.texelWidth  = 1.0f / (float)width;
        pc.texelHeight = 1.0f / (float)height;

        vkCmdPushConstants(frame->CommandBuffer, JFAPipelineLayout,
            VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(JFAPushConstants), &pc);

        VkViewport viewPort = VkViewport{ 0, (float)height, (float)width, -(float)height, 0, 1 };
        VkRect2D scissor = VkRect2D{ {0,0}, {width, height} };


        vkCmdSetViewport(frame->CommandBuffer, 0, 1, &viewPort);
        vkCmdSetScissor(frame->CommandBuffer, 0, 1, &scissor);
        vkCmdDraw(frame->CommandBuffer, 3, 1, 0, 0);

        vkCmdEndRendering(frame->CommandBuffer);

        Renderer::TransitionImageLayout(frame->CommandBuffer, dst->Image,
            VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

        std::swap(src, dst);
        if (dst == &MaskImages[frameContextIndex]) dst = tmp;
    }

    JFAFinalResults[frameContextIndex] = src;;
}

void SelectionRenderPass::RecordComposite(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev,
                                          Renderer::FrameContext* frame, uint32_t frameContextIndex)
{
    // Renderer::TransitionImageLayout(frame->CommandBuffer, ColorOutput->Image,
    //     VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);



    VkRenderingAttachmentInfo colorAttachment{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
    colorAttachment.imageView   = ColorOutput->ImageView;
    colorAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colorAttachment.loadOp      = VK_ATTACHMENT_LOAD_OP_LOAD;
    colorAttachment.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;

    VkRenderingInfo renderInfo{ VK_STRUCTURE_TYPE_RENDERING_INFO };
    renderInfo.renderArea           = { {0, 0}, { ColorOutput->Extent.width, ColorOutput->Extent.height } };
    renderInfo.layerCount           = 1;
    renderInfo.colorAttachmentCount = 1;
    renderInfo.pColorAttachments    = &colorAttachment;

    vkCmdBeginRendering(frame->CommandBuffer, &renderInfo);

    vkCmdBindPipeline(frame->CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
        (VkPipeline)CompositePipeline.Handle);

    // push descriptors for jfa and mask textures
    VkDescriptorImageInfo imageInfos[2] = {};
    imageInfos[0].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    imageInfos[0].imageView   = JFAFinalResults[frameContextIndex]->ImageView;
    imageInfos[0].sampler     = ctx.Bindless.Samplers[(uint32_t)SamplerType::LinearClamp];

    imageInfos[1].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    imageInfos[1].imageView   = MaskImages[frameContextIndex].ImageView;
    imageInfos[1].sampler     = ctx.Bindless.Samplers[(uint32_t)SamplerType::LinearClamp];

    VkWriteDescriptorSet writes[2] = {};
    writes[0].sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    writes[0].dstBinding      = 0;
    writes[0].descriptorCount = 1;
    writes[0].descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    writes[0].pImageInfo      = &imageInfos[0];

    writes[1].sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    writes[1].dstBinding      = 1;
    writes[1].descriptorCount = 1;
    writes[1].descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    writes[1].pImageInfo      = &imageInfos[1];

    vkCmdPushDescriptorSet(frame->CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
        CompositePipelineLayout, 0, 2, writes);

    struct CompositePushConstants {
        float    outlineThickness;
        float    texelWidth;
        float    texelHeight;
        float    _pad;
        Maths::Vec4 outlineColor;
    } pc;
    pc.outlineThickness = 2.0f;
    pc.texelWidth       = 1.0f / (float)ColorOutput->Extent.width;
    pc.texelHeight      = 1.0f / (float)ColorOutput->Extent.height;
    pc.outlineColor     = Maths::Vec4(1.0f, 0.75f, 0.25f, 1.0f);

    vkCmdPushConstants(frame->CommandBuffer, CompositePipelineLayout,
        VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(CompositePushConstants), &pc);

    VkViewport viewPort = VkViewport{ 0, (float)ColorOutput->Extent.height, (float)ColorOutput->Extent.width, -(float)ColorOutput->Extent.height, 0, 1 };
    VkRect2D scissor = VkRect2D{ {0,0}, { ColorOutput->Extent.width, ColorOutput->Extent.height } };
    vkCmdSetViewport(frame->CommandBuffer, 0, 1, &viewPort);
    vkCmdSetScissor(frame->CommandBuffer, 0, 1, &scissor);
    vkCmdDraw(frame->CommandBuffer, 3, 1, 0, 0);

    vkCmdEndRendering(frame->CommandBuffer);

    // Renderer::TransitionImageLayout(frame->CommandBuffer, ColorOutput->Image,
    //     VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
}


void SelectionRenderPass::BuildJFAPipeline(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev)
{
    // descriptor set layout — push descriptor, single combined image sampler
    VkDescriptorSetLayoutBinding binding{};
    binding.binding         = 0;
    binding.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    binding.descriptorCount = 1;
    binding.stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutCreateInfo setLayoutInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
    setLayoutInfo.flags        = VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR;
    setLayoutInfo.bindingCount = 1;
    setLayoutInfo.pBindings    = &binding;

    VkDescriptorSetLayout setLayout;
    vkCreateDescriptorSetLayout(dev.Device, &setLayoutInfo, nullptr, &setLayout);

    VkPushConstantRange pushRange{};
    pushRange.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    pushRange.offset     = 0;
    pushRange.size       = sizeof(int32_t) + sizeof(float) * 2; // stepSize, texelWidth, texelHeight

    VkPipelineLayoutCreateInfo layoutInfo{ VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
    layoutInfo.setLayoutCount         = 1;
    layoutInfo.pSetLayouts            = &setLayout;
    layoutInfo.pushConstantRangeCount = 1;
    layoutInfo.pPushConstantRanges    = &pushRange;

    vkCreatePipelineLayout(dev.Device, &layoutInfo, nullptr, &JFAPipelineLayout);
    JFASetLayout = setLayout;


    // shaders
    VkShaderModule vert = Renderer::LoadShader(dev.Device, "Engine/shaders/fullscreen.vert", shaderc_glsl_vertex_shader, {});
    VkShaderModule frag = Renderer::LoadShader(dev.Device, "Engine/shaders/selection/jfa.frag",        shaderc_glsl_fragment_shader, {});

    VkPipelineShaderStageCreateInfo stages[2] = {};
    stages[0] = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO };
    stages[0].stage  = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vert;
    stages[0].pName  = "main";
    stages[1] = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO };
    stages[1].stage  = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = frag;
    stages[1].pName  = "main";

    VkPipelineVertexInputStateCreateInfo   vertexInput   { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
    VkPipelineInputAssemblyStateCreateInfo inputAssembly { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO };
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineRasterizationStateCreateInfo rasterizer{ VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO };
    rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
    rasterizer.cullMode    = VK_CULL_MODE_NONE;
    rasterizer.frontFace   = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rasterizer.lineWidth   = 1.0f;

    VkPipelineMultisampleStateCreateInfo multisampling{ VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO };
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineColorBlendAttachmentState colorBlend{};
    colorBlend.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT;
    colorBlend.blendEnable    = VK_FALSE;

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

    VkFormat jfaFormat = VK_FORMAT_R16G16_SFLOAT;
    VkPipelineRenderingCreateInfo renderingInfo{ VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO };
    renderingInfo.colorAttachmentCount    = 1;
    renderingInfo.pColorAttachmentFormats = &jfaFormat;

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
    pipelineInfo.layout              = JFAPipelineLayout;

    VkPipeline pipeline;
    vkCreateGraphicsPipelines(dev.Device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline);
    JFAPipeline = { (uint64_t)pipeline };

    vkDestroyShaderModule(dev.Device, vert, nullptr);
    vkDestroyShaderModule(dev.Device, frag, nullptr);
}

void SelectionRenderPass::BuildCompositePipeline(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev)
{
    // two combined image samplers — jfa result and mask
    VkDescriptorSetLayoutBinding bindings[2] = {};
    bindings[0].binding         = 0;
    bindings[0].descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    bindings[0].descriptorCount = 1;
    bindings[0].stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT;
    bindings[1].binding         = 1;
    bindings[1].descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    bindings[1].descriptorCount = 1;
    bindings[1].stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutCreateInfo setLayoutInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
    setLayoutInfo.flags        = VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR;
    setLayoutInfo.bindingCount = 2;
    setLayoutInfo.pBindings    = bindings;

    VkDescriptorSetLayout setLayout;
    vkCreateDescriptorSetLayout(dev.Device, &setLayoutInfo, nullptr, &setLayout);

    VkPushConstantRange pushRange{};
    pushRange.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    pushRange.offset     = 0;
    pushRange.size       = sizeof(float) * 4 + sizeof(Maths::Vec4); // thickness, texelW, texelH, pad, color

    VkPipelineLayoutCreateInfo layoutInfo{ VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
    layoutInfo.setLayoutCount         = 1;
    layoutInfo.pSetLayouts            = &setLayout;
    layoutInfo.pushConstantRangeCount = 1;
    layoutInfo.pPushConstantRanges    = &pushRange;

    vkCreatePipelineLayout(dev.Device, &layoutInfo, nullptr, &CompositePipelineLayout);
    CompositeSetLayout = setLayout;

    VkShaderModule vert = Renderer::LoadShader(dev.Device, "Engine/shaders/fullscreen.vert",          shaderc_glsl_vertex_shader,   {});
    VkShaderModule frag = Renderer::LoadShader(dev.Device, "Engine/shaders/selection/composite.frag", shaderc_glsl_fragment_shader, {});

    VkPipelineShaderStageCreateInfo stages[2] = {};
    stages[0] = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO };
    stages[0].stage  = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vert;
    stages[0].pName  = "main";
    stages[1] = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO };
    stages[1].stage  = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = frag;
    stages[1].pName  = "main";

    VkPipelineVertexInputStateCreateInfo   vertexInput   { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
    VkPipelineInputAssemblyStateCreateInfo inputAssembly { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO };
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineRasterizationStateCreateInfo rasterizer{ VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO };
    rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
    rasterizer.cullMode    = VK_CULL_MODE_NONE;
    rasterizer.frontFace   = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rasterizer.lineWidth   = 1.0f;

    VkPipelineMultisampleStateCreateInfo multisampling{ VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO };
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    // alpha blend — composite outline over scene
    VkPipelineColorBlendAttachmentState colorBlend{};
    colorBlend.colorWriteMask      = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                                     VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    colorBlend.blendEnable         = VK_TRUE;
    colorBlend.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
    colorBlend.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    colorBlend.colorBlendOp        = VK_BLEND_OP_ADD;
    colorBlend.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    colorBlend.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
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



    VkFormat colorFormat = ctx.SwapchainImageFormat;
    VkPipelineRenderingCreateInfo renderingInfo{ VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO };
    renderingInfo.colorAttachmentCount    = 1;
    renderingInfo.pColorAttachmentFormats = &colorFormat;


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
    pipelineInfo.layout              = CompositePipelineLayout;

    VkPipeline pipeline;
    vkCreateGraphicsPipelines(dev.Device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline);
    CompositePipeline = { (uint64_t)pipeline };

    vkDestroyShaderModule(dev.Device, vert, nullptr);
    vkDestroyShaderModule(dev.Device, frag, nullptr);
}

} // namespace SF
