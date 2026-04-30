#pragma once
#include <volk.h>
#include <vk_mem_alloc.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include "SF/Renderer/RendererTypes.h"

namespace SF {

namespace Renderer {

// ---------------------------------------------------------------------------
// DeviceContext
// ---------------------------------------------------------------------------
// Owns the core Vulkan device-level state that is created once and shared
// read-only across all thread contexts after Init.
//
// Lifetime : Created before any other context. Destroyed after all others.
// Threading: Safe to read from any thread after InitDevice() returns.
//            Never written to post-init (except Deletions at shutdown).
//
// Queue handles live here because they are shared hardware resources —
// each thread context borrows the handle it needs rather than owning it.
//
// Queue layout:
//   RenderQueue  — graphics family, index 0 (render thread)
//   UIQueue      — graphics family, index 1 (UI thread)
//   PresentQueue — graphics family, index 2 (present thread, does warp pass)
//   ComputeQueue — dedicated compute family if available, else graphics index 3
//   UploadQueue  — dedicated transfer family (no graphics work)
// ---------------------------------------------------------------------------

struct DeviceContext {
    VkInstance               Instance       = VK_NULL_HANDLE;
    VkPhysicalDevice         PhysicalDevice = VK_NULL_HANDLE;
    VkDevice                 Device         = VK_NULL_HANDLE;
    VmaAllocator             Allocator      = VK_NULL_HANDLE;
    VkSurfaceKHR             Surface        = VK_NULL_HANDLE;
    VkDebugUtilsMessengerEXT DebugMessenger = VK_NULL_HANDLE;
    QueueFamilyIndices       QueueFamilies;
    SDL_Window*              Window         = nullptr;
    ImmediateContext         Immediate;
    DeletionQueue            Deletions;

    // Queue handles — assigned during CreateLogicalDevice, read-only after init
    VkQueue RenderQueue  = VK_NULL_HANDLE; // graphics family, index 0
    VkQueue UIQueue      = VK_NULL_HANDLE; // graphics family, index 1
    VkQueue PresentQueue = VK_NULL_HANDLE; // graphics family, index 2
    VkQueue UploadQueue  = VK_NULL_HANDLE; // dedicated transfer family
    VkQueue ComputeQueue = VK_NULL_HANDLE; // dedicated compute family or graphics index 3
    VkQueue PhysicsQueue = VK_NULL_HANDLE; // dedicated physics family or compute index 1 or graphics index 4
};
}

namespace Renderer {namespace Device {
// Call InitDevice first, before any other context.
// Call DestroyDevice last, after all other context Destroy calls.
void InitContext(DeviceContext& ctx, SDL_Window* window);
void DestroyContext(DeviceContext& ctx); 


template<typename... Features>
void ChainFeatures(void* root, Features&... features)
{
    std::array<void*, sizeof...(Features)> ptrs = { static_cast<void*>(&features)... };
    for (size_t i = 0; i + 1 < ptrs.size(); i++)
        static_cast<VkBaseOutStructure*>(ptrs[i])->pNext = static_cast<VkBaseOutStructure*>(ptrs[i + 1]);
    static_cast<VkBaseOutStructure*>(ptrs.back())->pNext = nullptr;
    static_cast<VkBaseOutStructure*>(root)->pNext = static_cast<VkBaseOutStructure*>(ptrs[0]);
}

}} // namespace Renderer::Device

} // namespace SF
