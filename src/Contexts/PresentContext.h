#pragma once
#include <volk.h>
#include <vk_mem_alloc.h>
#include <SDL3/SDL.h>

#include <vector>
#include <atomic>
#include <functional>

#include <glm/glm.hpp>

#include "RendererTypes.h"
#include "DeviceContext.h"
#include "RenderContext.h"

namespace Renderer {

// ---------------------------------------------------------------------------
// PresentContext
// ---------------------------------------------------------------------------
// Owns all resources used exclusively by the present thread.
// Manages the swapchain, warp pipeline, and present-side sync objects.
//
// Depends on: DeviceContext (read-only after device init)
// Reads from:  RenderContext::TimelineSemaphore at present time
//              (read-only, no ownership)
//
// Threading: All members must only be accessed from the present thread
//            after Init, except NeedsResize/TargetWidth/TargetHeight
//            which are atomics written from the event thread.
// ---------------------------------------------------------------------------


struct WarpPushConstant {
    glm::mat4 WarpMatrix;
    glm::vec2 UVScale;
};

struct SwapchainContext {
    VkSwapchainKHR           Swapchain      = VK_NULL_HANDLE;
    VkExtent2D               Extent         = {}; 
    VkFormat                 ImageFormat = VK_FORMAT_B8G8R8A8_UNORM;
    std::vector<VkImage>     Images;
    std::vector<VkImageView> ImageViews; 

    VkSwapchainKHR           PendingDestroySwapchain = VK_NULL_HANDLE;
    std::vector<VkImageView> PendingDestroyImageViews;

    int StableFrameCount     = 0;
    bool UsingFifo           = false;
};  



struct PresentSubmitContext {
    VkCommandBuffer CommandBuffer               = VK_NULL_HANDLE;
    VkFence         CompositeFinishedFence      = VK_NULL_HANDLE;
    VkSemaphore     ImageAvailableSemaphore     = VK_NULL_HANDLE;
};

struct SwapchainSync {
    VkSemaphore ImageAvailableSemaphore     = VK_NULL_HANDLE; // keeping for now
    VkFence     ImageReleasedFence          = VK_NULL_HANDLE;
    VkSemaphore CompositeFinishedSemaphore  = VK_NULL_HANDLE;
};

// std140 layout pads each uint64_t array element to 16 bytes
// So each address occupies 16 bytes: 8 bytes address + 8 bytes padding
struct PaddedAddress
{
    VkDeviceAddress address { 0 };
    uint64_t        _pad    { 0 };
};

struct PresentContext {

    VkQueue Queue     = VK_NULL_HANDLE;
    // --- Swapchain ---
    SwapchainContext CurrentSwapchain;
    std::vector<SwapchainSync> SwapchainSyncObjects;
    std::vector<PresentSubmitContext> SubmitContexts;


    VkSemaphore PresentTimeline = VK_NULL_HANDLE; 

    
    // --- Command infrastructure ---
    VkCommandPool   CommandPool = VK_NULL_HANDLE;



    // --- Warp pipeline ---
    VkDescriptorPool      Pool                 = VK_NULL_HANDLE;
    VkDescriptorSetLayout WarpDescriptorLayout = VK_NULL_HANDLE;
    VkPipelineLayout      WarpPipelineLayout   = VK_NULL_HANDLE;
    VkPipeline            WarpPipeline         = VK_NULL_HANDLE;
    VkSampler             Sampler              = VK_NULL_HANDLE;

    // --- Resize ---
    std::atomic<bool> bNeedsResize  { false };
    std::atomic<int>  TargetWidth  { 0 };
    std::atomic<int>  TargetHeight { 0 };

    ImmediateContext  Immediate;
    DeletionQueue     Deletions;
};    



}

namespace Renderer {namespace Present {

// ---------------------------------------------------------------------------
// Init / Destroy
// ---------------------------------------------------------------------------

// InitPresentContext must be called AFTER InitDevice and InitRenderContext
// (needs swapchain format and RenderContext::TimelineSemaphore at present time,
// but does not store a pointer to RenderContext).
void InitContext(PresentContext& ctx, DeviceContext& dev);
void DestroyContext(PresentContext& ctx, DeviceContext& dev);

// Call when NeedsResize is set — present thread only.
void RecreateSwapchain(PresentContext& ctx, DeviceContext& dev);
void DestroyPendingSwapchain(PresentContext& ctx, DeviceContext& dev);
// ---------------------------------------------------------------------------
// Present loop operations
// ---------------------------------------------------------------------------

VkResult AcquireNextFrame(PresentContext& ctx, DeviceContext& dev,
    uint32_t* outSwapchainIndex, VkSemaphore signalSemaphore);

void BeginWarpPass(PresentContext& ctx, VkCommandBuffer cmd, uint32_t swapchainIndex);
void DrawWarpQuad(PresentContext& ctx, VkCommandBuffer cmd, VkDescriptorSet warpSet, const WarpPushConstant& pc);
void EndWarpPass(PresentContext& ctx, VkCommandBuffer cmd, uint32_t swapchainIndex);

void Submit(
    PresentContext& ctx,
    DeviceContext& dev,
    VkCommandBuffer cmd,
    const std::vector<VkSemaphore>& waitSems,
    const std::vector<uint64_t>& waitValues,
    VkSemaphore signalBinarySem,
    VkFence signalFence,
    const std::vector<VkSemaphore>& signalTimelineSems,
    const std::vector<uint64_t>& signalTimelineValues
    );

void PresentFrame(
    PresentContext& ctx,
    DeviceContext& dev,
    uint32_t swapchainIndex,
    VkSemaphore waitSem,
    VkFence presentFence);


void ResizeRenderedFrame(PresentContext& ctx, DeviceContext& dev, RenderedFrameData* renderedFrame);


}}// namespace Renderer::Present