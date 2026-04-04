// pipelines/SimpleTexture.cpp
#include "PipelineCommon.h"

PipelineInfo SimpleTexture_Create(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev, PipelineParams params)
{
    VkShaderModule vert = Renderer::LoadShader(dev.Device,
        GetVertexShader(VertexType::Simple),
        shaderc_glsl_vertex_shader,
        {{ GetVertexDefine(VertexType::Simple), "" }});
    
    VkShaderModule frag = Renderer::LoadShader(dev.Device,
        GetMaterialShader(MaterialType::Texture),
        shaderc_glsl_fragment_shader,
        {{ GetVertexDefine(VertexType::Simple), "" }});

    VkPipelineShaderStageCreateInfo stages[2] = {};
    stages[0] = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO };
    stages[0].stage  = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vert;
    stages[0].pName  = "main";
    stages[1] = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO };
    stages[1].stage  = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = frag;
    stages[1].pName  = "main";

    auto result = BuildBindlessPipeline(ctx, dev, stages, 2, VertexType::Simple, MaterialType::Texture, "SimpleTexture", params);

    vkDestroyShaderModule(dev.Device, vert, nullptr);
    vkDestroyShaderModule(dev.Device, frag, nullptr);

    return result;
}