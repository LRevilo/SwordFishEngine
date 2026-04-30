#pragma once
#include <volk.h>
#include <vk_mem_alloc.h>
#include <deque>
#include <functional>
#include <optional>
#include "SF/Maths/Maths.h"

namespace SF {


// RendererTypes.h
// Shared Vulkan primitive types used across all renderer contexts.
// No RmlUI, no glm, no scene/game logic in this file.

namespace Renderer {

// ---------------------------------------------------------------------------
// GPU Resource Types
// ---------------------------------------------------------------------------

// Temporary CPU-side staging buffer kept alive until the GPU copy completes.
// Returned by UploadBuffer / UploadImage — caller owns it and must call
// FreeUpload() after the associated fence signals.
struct PendingUpload {
    VkBuffer      Buffer     = VK_NULL_HANDLE;
    VmaAllocation Allocation = nullptr;
};

struct AllocatedBuffer {
    VkBuffer      Buffer      = VK_NULL_HANDLE;
    VmaAllocation Allocation  = nullptr;
    VkDeviceSize  Size        = 0;
    void*         pMappedData = nullptr;
};

struct AllocatedImage {
    VkImage       Image      = VK_NULL_HANDLE;
    VkImageView   ImageView  = VK_NULL_HANDLE;
    VmaAllocation Allocation = nullptr;
    VkExtent3D    Extent     = {};
    VkFormat      Format     = VK_FORMAT_UNDEFINED;
};

// ---------------------------------------------------------------------------
// Utility Types
// ---------------------------------------------------------------------------

// LIFO deferred destruction queue.
// Push a destroy lambda immediately after creating a resource.
// Call Flush() in your context's Destroy() function.
// Always capture Vulkan handles by VALUE in lambdas, not by reference,
// to avoid dangling references if the context is ever moved. 

struct DeletionQueue {
    std::deque<std::function<void()>> Deletors;

    void PushFunction(std::function<void()>&& function) {
        Deletors.push_back(std::move(function));
    }

    void Flush() {
        for (auto it = Deletors.rbegin(); it != Deletors.rend(); ++it) {
            (*it)();
        }
        Deletors.clear();
    }
};

// Queue family indices resolved during physical device selection.
// Stored on DeviceContext — needed at resource allocation time by all contexts.
//
// GraphicsFamily — supports graphics + compute + transfer.
//                  RenderQueue, UIQueue, PresentQueue come from here.
// TransferFamily — dedicated transfer-only family for UploadQueue.
//                  Falls back to GraphicsFamily if no dedicated family exists.
// ComputeFamily  — dedicated compute family for ComputeQueue.
//                  Falls back to GraphicsFamily if no dedicated family exists.
struct QueueFamilyIndices {
    std::optional<uint32_t> GraphicsFamily;
    std::optional<uint32_t> TransferFamily;
    std::optional<uint32_t> ComputeFamily;
    std::optional<uint32_t> PhysicsFamily;

    bool HasDedicatedTransfer() const {
        return TransferFamily.has_value() &&
               TransferFamily.value() != GraphicsFamily.value();
    }
    bool HasDedicatedCompute() const {
        return ComputeFamily.has_value() &&
               ComputeFamily.value() != GraphicsFamily.value();
    }
    bool HasDedicatedPhysics() const {
        return PhysicsFamily.has_value() && ComputeFamily.has_value() &&
               PhysicsFamily.value() != ComputeFamily.value() &&
               PhysicsFamily.value() != GraphicsFamily.value();
    }
    bool IsComplete() const {
        return GraphicsFamily.has_value() && TransferFamily.has_value();
    }
};



struct ImmediateContext {
    VkCommandPool   CommandPool   = VK_NULL_HANDLE;
    VkCommandBuffer CommandBuffer = VK_NULL_HANDLE;
    VkFence         Fence         = VK_NULL_HANDLE;
    VkQueue         Queue         = VK_NULL_HANDLE;
};


// ---------------------------------------------------------------------------
// RenderedFrameData
// ---------------------------------------------------------------------------
// One slot in the triple-buffer exchange between the render thread and the
// present thread. The render thread writes Frame and UIFrame, then hands
// the slot to the present thread via the exchange atomic.
// The present thread reads WarpDescriptorSet / UIDescriptorSet to composite.
struct RenderedFrameData {
    uint64_t        FrameSyncID        = 0;
    AllocatedImage  Frame;
    Maths::Mat4       WarpMatrix         = Maths::Mat4(1.0f);
    VkDescriptorSet WarpDescriptorSet  = VK_NULL_HANDLE;

    // Signaled by the present thread after compositing this slot.
    // The render thread waits on this before resizing/destroying the image.
    VkSemaphore     PresentDoneTimeline = VK_NULL_HANDLE;
    uint64_t        PresentDoneSyncID   = 0;
};

// ---------------------------------------------------------------------------
// FrameContext
// ---------------------------------------------------------------------------
// Per-slot GPU resources used by the render thread.
// Maps directly to what was SceneRenderResource in Application, 
// one slot per scene buffer slot (3 slots total for the triple buffer).
// ---------------------------------------------------------------------------

struct FrameContext {
    VkFence                    Fence           = VK_NULL_HANDLE;
    VkCommandBuffer            CommandBuffer   = VK_NULL_HANDLE;
    std::vector<PendingUpload> PendingUploads;

};

struct UIVertex {
    Maths::Vec2 Position;
    uint8_t   Color[4];  // 4 bytes   
    uint32_t  _pad = 0;  // 4 bytes padding
    Maths::Vec2 TexCoord;
};


} // namespace Renderer

} // namespace SF
