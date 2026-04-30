#include "SF/Renderer/ShaderUtils.h"
#include <iostream>
#include <fstream>
#include "SF/Core/Log.h"   

namespace SF {

std::string Renderer::LoadShaderSource(const std::string& filepath)
{
    std::ifstream file(filepath, std::ios::ate | std::ios::binary);
    if (!file.is_open())
    {
        LOG_ERROR("[Shader] Failed to open shader file: {}", filepath);
        return "";
    }
    size_t fileSize = static_cast<size_t>(file.tellg());
    std::string buffer;
    buffer.resize(fileSize);
    file.seekg(0);
    file.read(buffer.data(), fileSize);
    file.close();
    return buffer;
}

std::vector<uint32_t> Renderer::CompileShader(
    const std::string& source,
    shaderc_shader_kind kind,
    const std::string& path,
    const char* entryPoint,
    const std::vector<std::pair<std::string, std::string>>& defines)
{
    shaderc::Compiler compiler;
    shaderc::CompileOptions options;
    options.SetOptimizationLevel(shaderc_optimization_level_performance);
    options.SetTargetEnvironment(shaderc_target_env_vulkan, shaderc_env_version_vulkan_1_4);
    options.SetIncluder(std::make_unique<ShaderIncluder>("Engine/shaders"));

    for (auto& [name, value] : defines)
        options.AddMacroDefinition(name, value);

    shaderc::SpvCompilationResult result =
        compiler.CompileGlslToSpv(source, kind, path.c_str(), entryPoint, options);

    if (result.GetCompilationStatus() != shaderc_compilation_status_success)
    {
        LOG_ERROR("[Shader] Compilation failed:\n{}", result.GetErrorMessage());
        ASSERT(false, "Shader compilation failed. See console for GLSL errors.");
    }
    return { result.cbegin(), result.cend() };
}

VkShaderModule Renderer::CreateShaderModule(VkDevice device, const std::vector<uint32_t>& code)
{
    VkShaderModuleCreateInfo createInfo{ VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO };
    createInfo.codeSize = code.size() * sizeof(uint32_t);
    createInfo.pCode    = code.data();

    VkShaderModule module;
    VK_CHECK(vkCreateShaderModule(device, &createInfo, nullptr, &module));
    return module;
}




VkShaderModule Renderer::LoadShader(VkDevice device, const std::string& path, shaderc_shader_kind kind,
                                     const std::vector<std::pair<std::string, std::string>>& defines)
{
    std::string source = LoadShaderSource(path);
    if (source.empty())
    {
        LOG_ERROR("[Shader] Failed to load shader source: {}", path);
        return VK_NULL_HANDLE;
    }

    auto spirv = CompileShader(source,  kind, path, "main", defines);
    if (spirv.empty())
        return VK_NULL_HANDLE;

    return CreateShaderModule(device, spirv);
}


Renderer::ShaderIncluder::ShaderIncluder(const std::filesystem::path& baseDir)
    : BaseDir(baseDir) {}

shaderc_include_result* Renderer::ShaderIncluder::GetInclude(
    const char* requested_source,
    shaderc_include_type type,
    const char* requesting_source,
    size_t include_depth)
{
    // filesystem::path handles separators correctly on all platforms
    std::filesystem::path fullPath = BaseDir / requested_source;
    std::ifstream         file(fullPath);

    auto* result = new shaderc_include_result();

    // if file not found, return an error result with a descriptive message
    // user_data is null so ReleaseInclude knows there is nothing to clean up
    if (!file.is_open())
    {
        static const std::string errorMsg = "could not open include file: " + fullPath.string();
        result->source_name        = "";
        result->source_name_length = 0;
        result->content            = errorMsg.c_str();
        result->content_length     = errorMsg.size();
        result->user_data          = nullptr;
        return result;
    }

    // read file contents and path into a single heap allocated struct
    // must be heap allocated because shaderc holds raw pointers into it
    // until ReleaseInclude is called
    auto* data = new IncludeData
    {
        fullPath.string(),
        std::string(std::istreambuf_iterator<char>(file),
                    std::istreambuf_iterator<char>())
    };

    // fill result with raw pointers into the heap allocated data
    result->source_name        = data->Name.c_str();
    result->source_name_length = data->Name.size();
    result->content            = data->Content.c_str();
    result->content_length     = data->Content.size();

    // store the heap allocated data so ReleaseInclude can find and delete it
    result->user_data = data;

    return result;
}

void Renderer::ShaderIncluder::ReleaseInclude(shaderc_include_result* result)
{
    if (result->user_data)
    {
        // recover and delete the heap allocated include data
        delete static_cast<IncludeData*>(result->user_data);
    }
    // delete the result struct itself
    delete result;
}

} // namespace SF
