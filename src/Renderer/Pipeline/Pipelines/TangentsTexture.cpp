// TangentsTexture.cpp
#include "PipelineCommon.h"
PipelineInfo TangentsTexture_Create(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev, PipelineParams params)
{
    VkShaderModule vert = Renderer::LoadShader(dev.Device,
        GetVertexShader(VertexType::Tangents),
        shaderc_glsl_vertex_shader,
        {{ GetVertexDefine(VertexType::Tangents), "" }});

    VkShaderModule frag = Renderer::LoadShader(dev.Device,
        GetMaterialShader(MaterialType::Texture),
        shaderc_glsl_fragment_shader,
        {{ GetVertexDefine(VertexType::Tangents), "" }});

    VkPipelineShaderStageCreateInfo stages[2] = {};
    stages[0] = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO };
    stages[0].stage  = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vert;
    stages[0].pName  = "main";
    stages[1] = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO };
    stages[1].stage  = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = frag;
    stages[1].pName  = "main";

    auto result = BuildBindlessPipeline(ctx, dev, stages, 2, VertexType::Tangents, MaterialType::Texture, "TangentsTexture", params);

    vkDestroyShaderModule(dev.Device, vert, nullptr);
    vkDestroyShaderModule(dev.Device, frag, nullptr);

    return result;
}