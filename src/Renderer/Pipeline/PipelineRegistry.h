// PipelineRegistry.h
#pragma once
#include <cstdint>
#include "GeometryTypes.h"
#include "MaterialTypes.h" 

namespace Renderer {
    struct RenderContext;
    struct DeviceContext;
}

struct PipelineParams {
    bool Wireframe  = false;
    bool DepthTest  = true;
    bool DepthWrite = true;
};

struct PipelineInfo {
    const char*  Name     = nullptr;
    uint64_t     Handle   = 0;
    uint64_t     Layout   = 0;
    VertexType   Vertex   = VertexType::Simple;
    MaterialType Material = MaterialType::PBR;
};    

// Define a PipelineName_Create function in a .cpp somewhere,
// ie:  
// PipelineInfo PipelineName_Create(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev, PipelineParams params) ; 
//
// then add PipelineName to this macro.
// This will create a PipelineID::PipelineName enum
// and add it to the pipeline vector in the render ctx
// The enum will evaluate to the index of that pipeline in the vector.


#define REGISTERED_PIPELINES \
    X(FullPBR)               \
    X(SimplePBR)             \
    X(FullTexture)           \
    X(SimpleTexture)         \
    X(FullUnlit)             \
    X(SimpleUnlit)



enum class PipelineID : uint32_t  {
    #define X(Name) Name,
    REGISTERED_PIPELINES
    #undef X
    COUNT
};

#define X(Name) PipelineInfo Name##_Create(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev, PipelineParams params = {});
REGISTERED_PIPELINES
#undef X


static constexpr PipelineID PipelineTable[(uint32_t)VertexType::Count][(uint32_t)MaterialType::Count] = 
{
    // None
    { PipelineID::SimplePBR, PipelineID::SimpleTexture, PipelineID::SimpleUnlit },
    // Simple
    { PipelineID::SimplePBR, PipelineID::SimpleTexture, PipelineID::SimpleUnlit },
    // Full
    { PipelineID::FullPBR,   PipelineID::FullTexture,   PipelineID::FullUnlit   },
};

inline PipelineID FindPipeline(VertexType vertex, MaterialType material)
{
    return PipelineTable[(uint32_t)vertex][(uint32_t)material];
}


void BuildAllPipelines(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev);
void RebuildPipeline(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev, PipelineID id, PipelineParams params = {});