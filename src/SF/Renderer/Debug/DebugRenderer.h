// DebugRenderer.h
#pragma once
#include <vector>
#include <volk.h>
#include "SF/Renderer/RendererTypes.h"
#include "SF/Renderer/Debug/AABBPushConstant.h"

namespace SF {

namespace Renderer {
    struct RenderContext;
    struct DeviceContext;
    struct FrameContext;
    struct AllocatedImage;
}

class DebugRenderer
{
public:
    Renderer::AllocatedImage* ColorOutput = nullptr;
    Renderer::AllocatedImage* DepthOutput = nullptr;

    void Init(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev);
    void Destroy(Renderer::DeviceContext& dev);

    void RecordAABBs(Renderer::RenderContext& ctx, 
                     Renderer::DeviceContext& dev,
                     Renderer::FrameContext* frame, 
                     uint32_t frameContextIndex,
                     const std::vector<AABBPushConstant>& aabbs);

private:
    VkPipeline       AABBPipeline       = VK_NULL_HANDLE;
    VkPipelineLayout AABBPipelineLayout = VK_NULL_HANDLE;
        // one SSBO per frame in flight
    std::vector<Renderer::AllocatedBuffer> AABBBuffers;
    uint32_t                               MaxAABBCount = 1000000;
    
    void BuildAABBPipeline(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev);
};

} // namespace SF
