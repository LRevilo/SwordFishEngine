#pragma once
#include <cstdint>
#include "SF/Renderer/PipelineCommon.h"


namespace SF {

namespace Renderer {
    struct RenderContext;
    struct DeviceContext;
    struct FrameContext;
    struct AllocatedImage;
}


class SkyboxRenderPass {
public:
    void Init(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev);
    void Destroy(Renderer::DeviceContext& dev);
    void Record(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev,
                Renderer::FrameContext* frame, uint32_t frameContextIndex,
                uint32_t& commandOffset);
 
    Renderer::AllocatedImage* ColorOutput = nullptr;
    Renderer::AllocatedImage* DepthOutput  = nullptr;
    uint32_t SkyboxTextureID;

private:
    PipelineInfo Pipeline;
};
          

}