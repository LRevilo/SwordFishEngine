#pragma once
#include <volk.h>
#include <vk_mem_alloc.h> 
#include <vector>
#include "SF/Contexts/DeviceContext.h"
#include "SF/Renderer/RendererTypes.h"
#include "SF/Managers/GeometryManager.h"
#include "SF/Managers/TextureManager.h"
#include "SF/Core/RingBuffer.h" 
#include "SF/Asset/AssetCommands.h"

namespace SF {


struct SceneContext;


namespace Renderer { 
    struct RenderContext; // forward declare 


// ---------------------------------------------------------------------------
// UploadContext
// ---------------------------------------------------------------------------
// Owns the transfer-queue Vulkan state used exclusively by the upload thread.
// Receives load commands from the render thread, loads assets from disk,
// uploads to GPU via the transfer queue, then posts completion commands
// back to the render thread via the completion ring buffers.
//
// Lifetime : Initialised before the upload thread starts.
//            Destroyed after the upload thread exits.
// Threading: Owned exclusively by the upload thread post-init.
//            GeometryCompletions and TextureCompletions are the only
//            cross-thread touch points — upload thread pushes,
//            render thread drains.
//
// Queue layout:
//   Uses Dev.UploadQueue — dedicated transfer family.
// ---------------------------------------------------------------------------

struct UploadContext
{
    VkQueue       Queue           = VK_NULL_HANDLE;
    VkCommandPool CommandPool     = VK_NULL_HANDLE;
    VkCommandBuffer CommandBuffer = VK_NULL_HANDLE;
    VkFence       Fence           = VK_NULL_HANDLE;

    // Staging buffers waiting to be freed after GPU upload completes
    std::vector<Renderer::PendingUpload> PendingUploads;  

    
    // --- Incoming tasks (Render Thread → Upload Thread) ---
    // RingBuffer<GeometryCommand, 128> GeometryTasks;
    // RingBuffer<TextureCommand,  128> TextureTasks;

     // --- Incoming tasks (App Thread -> Upload Thread) ---
    RingBuffer<AssetCommand,  1024> AssetTasks;   

    // Free spans  (Render thread -> Upload thread)
    RingBuffer<GeometryResource, 1024> GeometryFreeQueue; 
    RingBuffer<SkinResource, 1024>     SkinFreeQueue;

    
    ImmediateContext Immediate;
    DeletionQueue Deletions;
};
} 


namespace Renderer { namespace Upload {

void InitContext(UploadContext& ctx, DeviceContext& dev);
void DestroyContext(UploadContext& ctx, DeviceContext& dev);

void BeginCommandBuffer(UploadContext& ctx);
void SubmitCommandBuffer(UploadContext& ctx);   
void FreePendingUploads(UploadContext& ctx, DeviceContext& dev);


bool ProcessAssetTasks(UploadContext& ctx, DeviceContext& dev, RenderContext& renderCtx, SceneContext& sceneCtx);

GeometryResource UploadMesh(UploadContext& ctx, DeviceContext& dev, RenderContext& renderCtx, const Mesh& cpuMesh);   

size_t BytesPerPixel(VkFormat format);
TextureResource UploadTexture(UploadContext& uploadCtx, DeviceContext& devCtx,
                               const void* data, uint32_t width, uint32_t height,
                               VkFormat format); 
                               
SkinResource UploadSkin(Renderer::UploadContext& uploadCtx, Renderer::DeviceContext& devCtx, RenderContext& renderCtx,
                        const std::vector<uint32_t>& jointOffsets);


}}

} // namespace SF
