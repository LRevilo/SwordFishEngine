// SelectionRenderPass.h
#pragma once
#include "SF/Renderer/RenderPasses/RenderPass.h"

namespace SF {

class SelectionRenderPass : public RenderPass
{
public:
    // Owned resources
    std::vector<Renderer::AllocatedImage> MaskImages;   // R8 - one per frame context
    std::vector<Renderer::AllocatedImage> JFA_A;        // RG16F - ping pong
    std::vector<Renderer::AllocatedImage> JFA_B;        // RG16F - ping pong

    // Inputs
    Renderer::AllocatedImage* ColorOutput = nullptr;    // main color buffer to composite onto

    void Init(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev, uint32_t frameCount) override;
    void Destroy(Renderer::DeviceContext& dev) override;

    PipelineInfo BuildPipeline(Renderer::RenderContext& ctx,
                               Renderer::DeviceContext& dev,
                               uint32_t pipelineID) override;

    void Record(Renderer::RenderContext& ctx,
                Renderer::DeviceContext& dev,
                Renderer::FrameContext* frame,
                uint32_t frameContextIndex,
                uint32_t& commandOffset) override;

private:   

    VkPipelineLayout SeedPipelineLayout      = VK_NULL_HANDLE;
    VkPipelineLayout JFAPipelineLayout       = VK_NULL_HANDLE;
    VkPipelineLayout CompositePipelineLayout = VK_NULL_HANDLE;

    VkDescriptorSetLayout JFASetLayout       = VK_NULL_HANDLE;
    VkDescriptorSetLayout CompositeSetLayout = VK_NULL_HANDLE;


    PipelineInfo     JFAPipeline             = {};
    PipelineInfo     CompositePipeline       = {};   

    std::vector<Renderer::AllocatedImage*> JFAFinalResults; // one per frame context



    void RecordSeedPass(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev,
                        Renderer::FrameContext* frame, uint32_t frameContextIndex,
                        uint32_t& commandOffset);

    void RecordJFAPasses(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev,
                         Renderer::FrameContext* frame, uint32_t frameContextIndex);

    void RecordComposite(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev,
                         Renderer::FrameContext* frame, uint32_t frameContextIndex);  

    void BuildJFAPipeline(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev);
    void BuildCompositePipeline(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev);
};

} // namespace SF
