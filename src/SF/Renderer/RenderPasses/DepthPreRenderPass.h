// DepthPreRenderPass.h
#pragma once
#include "SF/Renderer/RenderPasses/RenderPass.h"

namespace SF {

class DepthPreRenderPass : public RenderPass
{
public:

    std::vector<Renderer::AllocatedImage> DepthImages;

    
    Renderer::AllocatedImage* ColorOutput;

    void Init(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev, uint32_t frameCount) override;
    void Destroy(Renderer::DeviceContext& dev) override;


    PipelineInfo BuildPipeline(Renderer::RenderContext& ctx,
                               Renderer::DeviceContext& dev,
                               uint32_t pipelineID) override;

    void Resize(Renderer::RenderContext& ctx,
                Renderer::DeviceContext& dev,
                uint32_t frameContextIndex,
                uint32_t width, uint32_t height) override;

    void Record(Renderer::RenderContext& ctx,
                Renderer::DeviceContext& dev,
                Renderer::FrameContext* frame,
                uint32_t frameContextIndex,
                uint32_t& commandOffset) override;
};

} // namespace SF
