#pragma once
#include <volk.h>
#include <shaderc/shaderc.hpp>
#include <string>
#include <vector>
#include <filesystem>

namespace SF {

namespace Renderer {

// ---------------------------------------------------------------------------
// ShaderUtils
// ---------------------------------------------------------------------------
// Stateless shader compilation utilities.
// No context dependencies — safe to call from any thread as long as
// each thread uses its own shaderc::Compiler instance (shaderc is not
// thread-safe when sharing a compiler across threads).
// ---------------------------------------------------------------------------

// Load a GLSL source file from disk and return it as a string.
std::string LoadShaderSource(const std::string& filepath);

// Compile a GLSL source string to SPIR-V.
// Asserts and halts on compilation failure, printing the error to stderr.
std::vector<uint32_t> CompileShader(
    const std::string& source,
    shaderc_shader_kind kind,
    const std::string& path,
    const char* entryPoint = "main",
    const std::vector<std::pair<std::string, std::string>>& defines = {});

// Create a VkShaderModule from a SPIR-V binary.
// The module must be destroyed by the caller after pipeline creation.
VkShaderModule CreateShaderModule(VkDevice device, const std::vector<uint32_t>& code);


// Loading, compiling, and creating a shader module from a path.
VkShaderModule LoadShader(VkDevice device, const std::string& path, shaderc_shader_kind kind,
                          const std::vector<std::pair<std::string, std::string>>& defines = {});

class ShaderIncluder : public shaderc::CompileOptions::IncluderInterface
{
public:
    // store the base directory where shader includes will be looked up from
    ShaderIncluder(const std::filesystem::path& baseDir);

    // called by shaderc when it encounters an #include directive
    // requested_source = the filename in the #include e.g. "material_common.glsl"
    shaderc_include_result* GetInclude(
        const char* requested_source, 
        shaderc_include_type type, 
        const char* requesting_source, 
        size_t include_depth) override;

    // called by shaderc when it is done with the included content
    // we clean up all heap allocations made in GetInclude
    void ReleaseInclude(shaderc_include_result* result) override;

private:
    // holds heap allocated strings that shaderc's C interface needs to stay alive
    // until ReleaseInclude is called
    struct IncludeData
    {
        std::string Name;
        std::string Content;
    };
    
    std::filesystem::path BaseDir;
};


} // namespace Renderer

} // namespace SF
