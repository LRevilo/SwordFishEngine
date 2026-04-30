// MainRenderPass.h
#pragma once
#include "SF/Renderer/RenderPasses/RenderPass.h"

namespace SF {

class MainRenderPass : public RenderPass
{
public:
    // Owned resources — one per frame context
    std::vector<Renderer::AllocatedImage> DepthImages;

    // Inputs from other passes — indexed by frameContextIndex  

    std::vector<Renderer::AllocatedImage>* ShadowMaps         = nullptr; // from ShadowRenderPass
    std::vector<Renderer::AllocatedImage>* DepthPrePassImages = nullptr; // from DepthPreRenderPass 

    // Outputs
    Renderer::AllocatedImage* ColorOutput = nullptr;                // set each frame in Begin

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
