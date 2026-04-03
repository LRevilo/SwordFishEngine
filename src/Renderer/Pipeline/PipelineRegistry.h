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
    VertexLayout Vertex   = VertexLayout::Simple;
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
    X(SimpleBasic)





enum class PipelineID : uint8_t {
    #define X(Name) Name,
    REGISTERED_PIPELINES
    #undef X
    COUNT
};

#define X(Name) PipelineInfo Name##_Create(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev, PipelineParams params = {});
REGISTERED_PIPELINES
#undef X

void BuildAllPipelines(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev);
void RebuildPipeline(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev, PipelineID id, PipelineParams params = {});