#pragma once
#include <volk.h>
#include <vk_mem_alloc.h>

#include "SF/Maths/Maths.h"

#include <RmlUi/Core/Vertex.h>
#include <vector>

#include "SF/Renderer/RendererTypes.h"
#include "SF/Contexts/DeviceContext.h"
#include "SF/Contexts/SceneContext.h"
#include "SF/Managers/UITextureManager.h"
#include "SF/Managers/UIGeometryManager.h"

namespace SF {

namespace Renderer {      
    
struct FrameContext;
struct RenderContext;
struct PresentContext;

struct BindlessTextureRegistry {
    VkDescriptorSetLayout Layout   = VK_NULL_HANDLE;
    VkDescriptorPool      Pool     = VK_NULL_HANDLE;
    VkDescriptorSet       Set      = VK_NULL_HANDLE;
    uint32_t              Capacity = 4096;
    uint32_t              NextSlot = 0;
    std::vector<uint32_t> FreeList;

    uint32_t AllocSlot() {
        if (!FreeList.empty()) {
            uint32_t slot = FreeList.back();
            FreeList.pop_back();
            return slot;
        }
        return NextSlot++;
    }

    void FreeSlot(uint32_t slot) {
        FreeList.push_back(slot);
    }
};  


// ---------------------------------------------------------------------------
// UIRenderContext
// ---------------------------------------------------------------------------
struct UIRenderContext { 
    VkQueue Queue                                = VK_NULL_HANDLE;
    VkCommandPool CommandPool                    = VK_NULL_HANDLE; 
    VkCommandPool ImmediateCommandPool           = VK_NULL_HANDLE; // One-shot uploads
    VkFence       ImmediateFence                 = VK_NULL_HANDLE;
    VkSemaphore   TimelineSemaphore              = VK_NULL_HANDLE;
    FrameContext  FrameContext;

    // --- Pipeline resources ---
    VkDescriptorPool      Pool                   = VK_NULL_HANDLE;
    VkDescriptorSetLayout DescriptorLayout       = VK_NULL_HANDLE;
    VkPipelineLayout      PipelineLayout         = VK_NULL_HANDLE;
    VkPipeline            Pipeline               = VK_NULL_HANDLE;
    VkSampler             Sampler                = VK_NULL_HANDLE;
    VkSampler             DefaultSampler         = VK_NULL_HANDLE;
    VkDescriptorSet       DefaultWhiteTextureSet = VK_NULL_HANDLE;
    AllocatedImage        DefaultWhiteTexture;


    

    // --- Resource managers ---
    UITextureManager  TextureManager;
    BindlessTextureRegistry BindlessTextures;

    UIGeometryManager GeometryManager;     


    // --- Resize ---
    std::atomic<bool> bNeedsResize  { false };
    std::atomic<int>  TargetWidth  { 0 };
    std::atomic<int>  TargetHeight { 0 };

    
    ImmediateContext  Immediate;
    DeletionQueue     Deletions;
};

} 


namespace Renderer { namespace UI {
// ---------------------------------------------------------------------------
// UIPushConstants
// ---------------------------------------------------------------------------
struct alignas(16) PushConstants {
    Maths::Mat4 Transform; 
    uint64_t  VertexBufferAddress; 
    uint32_t  TextureIndex;
    uint32_t  _pad;
};






// ---------------------------------------------------------------------------
// Init / Destroy
// ---------------------------------------------------------------------------
void InitContext(UIRenderContext& ctx, DeviceContext& dev, VkFormat swapchainFormat);
void DestroyContext(UIRenderContext& ctx, DeviceContext& dev);
void ShutdownResources(UIRenderContext& ctx, DeviceContext& dev);    


// ---------------------------------------------------------------------------
// Descriptor sets
// ---------------------------------------------------------------------------
VkDescriptorSet CreateDescriptorSet(UIRenderContext& ctx, DeviceContext& dev, VkImageView imageView);
void            FreeDescriptorSet(UIRenderContext& ctx, DeviceContext& dev, VkDescriptorSet& set);

// ---------------------------------------------------------------------------
// App thread operations
// ---------------------------------------------------------------------------

void CommitCommands(UIRenderContext& ctx, UIData* data);
void PopRecycles(UIRenderContext& ctx);

// ---------------------------------------------------------------------------
// Render thread operations
// ---------------------------------------------------------------------------
void CommitRecycles(UIRenderContext& ctx);
void WriteBindlessTexture(BindlessTextureRegistry& registry, DeviceContext& dev,
    VkSampler sampler, uint32_t slot, VkImageView imageView);
void ProcessGeometryCommand(UIRenderContext& ctx, DeviceContext& dev, FrameContext* frameCtx, UIGeometryCommand& gcmd);
void ProcessTextureCommand(UIRenderContext& ctx, DeviceContext& dev, FrameContext* frameCtx, UITextureCommand& tcmd);
void UpdateGPUGeometry(UIRenderContext& ctx, DeviceContext& dev, FrameContext* frameCtx, UIData* data);
void UpdateGPUTextures(UIRenderContext& ctx, DeviceContext& dev, FrameContext* frameCtx, UIData* data);
void FlushDeferredRenderCommands(UIRenderContext& ctx, DeviceContext& dev, FrameContext *frameCtx, uint64_t syncID);

void ResizeRenderedFrame(UIRenderContext& ctx, PresentContext& presentCtx, DeviceContext& dev, RenderedFrameData* renderedFrame);

void Begin(UIRenderContext& ctx, DeviceContext& dev, UIData* data, FrameContext* frameCtx, RenderedFrameData* renderedFrame); 

void Render(UIRenderContext& ctx, 
            UIData* data, 
            FrameContext* frameCtx,
            RenderedFrameData* renderedFrame);
    
void End(UIRenderContext& ctx, FrameContext* frameCtx, RenderedFrameData* renderedFrame);
void Submit(UIRenderContext& ctx, FrameContext* frameCtx, RenderedFrameData* renderedFrame);



}} // namespace Renderer::UI

} // namespace SF
