// PipelineRegistry.cpp
#include "PipelineRegistry.h"
#include "RenderContext.h"
#include "DeviceContext.h"
#include <volk.h>
#include "Log.h"


void BuildAllPipelines(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev)
{
    ctx.Pipelines.resize((uint32_t)PipelineID::Count);
    #define X(Name) \
        LOG("[Pipeline] Building " #Name "..."); \
        ctx.Pipelines[(uint32_t)PipelineID::Name] = Name##_Create(ctx, dev, {}); \
        LOG("[Pipeline] " #Name " done.");
    REGISTERED_PIPELINES
    #undef X
}

void RebuildPipeline(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev, PipelineID id, PipelineParams params) {
    vkDeviceWaitIdle(dev.Device);
    vkDestroyPipeline(dev.Device, (VkPipeline)ctx.Pipelines[(uint32_t )id].Handle, nullptr);
    switch (id) {
        #define X(Name) case PipelineID::Name: ctx.Pipelines[(uint32_t )id] = Name##_Create(ctx, dev, params); break;
        REGISTERED_PIPELINES
        #undef X
        default: break;
    }
}