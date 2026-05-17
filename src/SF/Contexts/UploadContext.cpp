#include "SF/Contexts/UploadContext.h" 
#include "SF/Contexts/RenderContext.h"
#include "SF/Contexts/SceneContext.h"
#include "SF/Renderer/RenderUtils.h"
#include "SF/Asset/GltfLoader.h"
#include "SF/Core/Log.h"
#include "SF/Renderer/Skybox.h"

namespace SF {

namespace Renderer { namespace Upload {

void InitContext(UploadContext& ctx, DeviceContext& dev)
{
    ctx.Queue = dev.UploadQueue;

    // --- Immediate context first, available for use during init ---
    Renderer::InitImmediateContext(ctx.Immediate, dev, dev.UploadQueue,
        dev.QueueFamilies.TransferFamily.value());
    ctx.Deletions.PushFunction([&ctx, &dev]() {
        Renderer::DestroyImmediateContext(ctx.Immediate, dev);
    });

    // --- Command pool (transfer family) ---
    VkCommandPoolCreateInfo poolInfo{ VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
    poolInfo.queueFamilyIndex = dev.QueueFamilies.TransferFamily.value();
    poolInfo.flags            = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    VK_CHECK(vkCreateCommandPool(dev.Device, &poolInfo, nullptr, &ctx.CommandPool));
    ctx.Deletions.PushFunction([&ctx, &dev]() {
        vkDestroyCommandPool(dev.Device, ctx.CommandPool, nullptr);
    });

    // --- Command buffer ---
    VkCommandBufferAllocateInfo allocInfo{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
    allocInfo.commandPool        = ctx.CommandPool;
    allocInfo.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandBufferCount = 1;
    VK_CHECK(vkAllocateCommandBuffers(dev.Device, &allocInfo, &ctx.CommandBuffer));

    // --- Fence (starts signalled so first wait returns immediately) ---
    VkFenceCreateInfo fenceInfo{ VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
    // fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT; // don't start signalled.
    VK_CHECK(vkCreateFence(dev.Device, &fenceInfo, nullptr, &ctx.Fence));
    ctx.Deletions.PushFunction([&ctx, &dev]() {
        vkDestroyFence(dev.Device, ctx.Fence, nullptr);
    });

}

void DestroyContext(UploadContext& ctx, DeviceContext& dev)
{    
    LOG("DestroyContext Upload");
    FreePendingUploads(ctx, dev);
    ctx.Deletions.Flush();
}
void BeginCommandBuffer(UploadContext& ctx)
{
    vkResetCommandBuffer(ctx.CommandBuffer, 0);
    VkCommandBufferBeginInfo beginInfo{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(ctx.CommandBuffer, &beginInfo);
}

void SubmitCommandBuffer(UploadContext& ctx)
{
    VkMemoryBarrier barrier{ VK_STRUCTURE_TYPE_MEMORY_BARRIER };
    barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT;
                            
                            
    vkCmdPipelineBarrier(ctx.CommandBuffer,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
        0, 1, &barrier, 0, nullptr, 0, nullptr);

    vkEndCommandBuffer(ctx.CommandBuffer);

    VkSubmitInfo submitInfo{ VK_STRUCTURE_TYPE_SUBMIT_INFO };
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers    = &ctx.CommandBuffer;
    VK_CHECK(vkQueueSubmit(ctx.Queue, 1, &submitInfo, ctx.Fence));
}

void FreePendingUploads(UploadContext& ctx, DeviceContext& dev)
{
    for (auto& upload : ctx.PendingUploads)
        vmaDestroyBuffer(dev.Allocator, upload.Buffer, upload.Allocation);
    ctx.PendingUploads.clear();
}






bool ProcessAssetTasks(Renderer::UploadContext& uploadCtx, Renderer::DeviceContext& devCtx, 
                       Renderer::RenderContext& renderCtx, SceneContext& sceneCtx)
{   

    // Pop recycles from previous frame before acquiring new spans
    renderCtx.Geometry.PopRecycles();
    renderCtx.Textures.PopRecycles();
    renderCtx.Skins.PopRecycles();
    sceneCtx.AssetMaterials.PopRecycles();
    sceneCtx.AssetHierarchy.PopRecycles();
    sceneCtx.AssetTransforms.PopRecycles();
    sceneCtx.AssetSkinJoints.PopRecycles();
    sceneCtx.AssetBoundingSpheres.PopRecycles(); 
    sceneCtx.AssetPrimitives.PopRecycles();                                    


    // freeing geo/textures/skins must also go through the upload ctx 
    // to free on the render ctx allocator allocator 
    // this is messy
    GeometryResource freeGeoRes;
    while (uploadCtx.GeometryFreeQueue.pop(freeGeoRes))
    {  
        uint32_t vertexByteSize = freeGeoRes.VertexCount * freeGeoRes.VertexStride;
        uint32_t indexByteSize  = freeGeoRes.IndexCount  * sizeof(uint32_t);
        renderCtx.Bindless.GeometryVertexAllocator.Free({ freeGeoRes.VertexByteOffset, vertexByteSize });
        renderCtx.Bindless.GeometryIndexAllocator.Free({ freeGeoRes.IndexByteOffset,  indexByteSize  });
    }

    SkinResource freeSkinRes;
    while (uploadCtx.SkinFreeQueue.pop(freeSkinRes))
    {  
        renderCtx.Bindless.SkinAllocator.Free({ freeSkinRes.SkinOffset, freeSkinRes.JointCount });
    }

    AssetCommand cmd;
    bool hasWork = false;

    while (uploadCtx.AssetTasks.pop(cmd)) {
        if (!hasWork) {
            hasWork = true;
            BeginCommandBuffer(uploadCtx);
        }
        if (std::holds_alternative<AssetCommands::LoadModel>(cmd)) {
            GltfLoader::ProcessLoad(uploadCtx, devCtx, renderCtx, sceneCtx, cmd);
        }
        else if (std::holds_alternative<AssetCommands::LoadSkybox>(cmd)){
            //GltfLoader::ProcessLoad(uploadCtx, devCtx, renderCtx, sceneCtx, cmd);
            auto& c = std::get<AssetCommands::LoadSkybox>(cmd);
            auto& pending = c.Pending; 
            auto& path = pending->Info.Path;
            auto ext = path.extension().string();
            if (ext != ".exr" || ext != ".EXR" ) {LOG_WARN("No skybox loader for ext: {}", ext); break;};

            auto skybox = SF::LoadSkyboxEXR(path);
            
            pending->Resources.Textures.push_back(
                Renderer::Upload::UploadTexture(uploadCtx, devCtx, skybox.pixels.data(), skybox.width, skybox.height, VK_FORMAT_R32G32B32A32_SFLOAT)
            );

            int32_t pendingCount = 0;
            if (!pending->Resources.Textures.empty())
            {
                pending->Info.TextureSpan = renderCtx.Textures.AcquireSpan(pending->Resources.Textures.size());
                pending->Info.Type       |= (AssetType::Texture | AssetType::Skybox);
                ++pendingCount;
                pending->PendingCount.store(pendingCount, std::memory_order_relaxed);
                renderCtx.Textures.AddCommand(TextureCommands::Ready{ pending });
            }

        }
        else if (std::holds_alternative<AssetCommands::Free>(cmd))
        {
            auto& task = std::get<AssetCommands::Free>(cmd);
            auto& info = task.Pending->Info;

            if (info.Has(AssetType::Geometry))
            {
                GeometryCommands::Destroy destroyCmd{ task.Pending };
                renderCtx.Geometry.AddCommand(destroyCmd);
            }
            if (info.Has(AssetType::Texture))
            {
                TextureCommands::Destroy destroyCmd{ task.Pending };
                renderCtx.Textures.AddCommand(destroyCmd);
            }
            if (info.Has(AssetType::Skeleton))
            {
                SkinCommands::Destroy destroyCmd{ task.Pending };
                renderCtx.Skins.AddCommand(destroyCmd);
            }
        }
    }

    // ── Commit all commands to their managers ──────────────────────────────
    if (hasWork)
    {
        renderCtx.Geometry.CommitCommands();
        renderCtx.Textures.CommitCommands();
        renderCtx.Skins.CommitCommands();
        sceneCtx.AssetMaterials.CommitCommands();
        sceneCtx.AssetHierarchy.CommitCommands();
        sceneCtx.AssetTransforms.CommitCommands();
        sceneCtx.AssetSkinJoints.CommitCommands();
        sceneCtx.AssetBoundingSpheres.CommitCommands();
        sceneCtx.AssetPrimitives.CommitCommands();

        Renderer::Upload::SubmitCommandBuffer(uploadCtx);
        vkWaitForFences(devCtx.Device, 1, &uploadCtx.Fence, VK_TRUE, UINT64_MAX);
        vkResetFences(devCtx.Device, 1, &uploadCtx.Fence);
        Renderer::Upload::FreePendingUploads(uploadCtx, devCtx);
    }

    return hasWork;
}






// ---------------------------------------------------------------------------
// Geometry
// ---------------------------------------------------------------------------
GeometryResource UploadMesh(UploadContext& ctx, DeviceContext& dev, RenderContext& renderCtx, const Mesh& cpuMesh)
{
    GeometryResource resource;

    size_t vertexByteSize = cpuMesh.Vertices.Size() * cpuMesh.Vertices.Stride();
    size_t indexByteSize  = cpuMesh.Indices.size()  * sizeof(uint32_t);

    PoolSpan<uint32_t> vertexSpan = renderCtx.Bindless.GeometryVertexAllocator.Allocate(static_cast<uint32_t>(vertexByteSize));
    PoolSpan<uint32_t> indexSpan  = renderCtx.Bindless.GeometryIndexAllocator.Allocate(static_cast<uint32_t>(indexByteSize));

    //LOG("UPLOADING MESH, CMD BUFFER: {}, GEO BUFFER: {} ", (void*)ctx.CommandBuffer, (void*)renderCtx.Bindless.GeometryVertexBuffer.Buffer);

    ctx.PendingUploads.push_back(UploadToBuffer(dev, ctx.CommandBuffer,
        renderCtx.Bindless.GeometryVertexBuffer, vertexSpan.Start, vertexByteSize, cpuMesh.Vertices.RawData()));

    ctx.PendingUploads.push_back(UploadToBuffer(dev, ctx.CommandBuffer,
        renderCtx.Bindless.GeometryIndexBuffer, indexSpan.Start, indexByteSize, cpuMesh.Indices.data()));

    resource.VertexByteOffset = vertexSpan.Start;
    resource.VertexCount      = static_cast<uint32_t>(cpuMesh.Vertices.Size());
    resource.IndexByteOffset  = indexSpan.Start;
    resource.IndexCount       = static_cast<uint32_t>(cpuMesh.Indices.size());
    resource.VertexStride     = cpuMesh.Vertices.Stride();
    
    return resource;
}


// ---------------------------------------------------------------------------
// Textures
// ---------------------------------------------------------------------------   

size_t BytesPerPixel(VkFormat format) {
    switch (format) {
        case VK_FORMAT_R8G8B8A8_UNORM:
        case VK_FORMAT_R8G8B8A8_SRGB:  return 4;
        case VK_FORMAT_R16G16B16A16_SFLOAT: return 8;
        case VK_FORMAT_R32G32B32A32_SFLOAT: return 16;
        default: throw std::runtime_error("Unknown format in BytesPerPixel");
    }
}


TextureResource UploadTexture(UploadContext& uploadCtx, DeviceContext& devCtx,
                               const void* data, uint32_t width, uint32_t height,
                               VkFormat format)
{
    TextureResource resource;

    // Allocate GPU image  


    VkExtent3D extent { width, height, 1 };
    resource.GPUImage = AllocateImage(devCtx, extent, format,
        VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT);

    // Upload pixel data via staging buffer, keep staging alive until fence signals 
    size_t dataSize = width * height * BytesPerPixel(format);
    PendingUpload pending = UploadImage(devCtx, uploadCtx.CommandBuffer, resource.GPUImage, data, dataSize, true);
    uploadCtx.PendingUploads.push_back(pending);


    return resource;
}  

// SKIN 

SkinResource UploadSkin(Renderer::UploadContext& uploadCtx, Renderer::DeviceContext& devCtx, RenderContext& renderCtx,
                        const std::vector<uint32_t>& jointOffsets)
{
    // SkinResource resource;
    // resource.JointCount = static_cast<uint32_t>(jointOffsets.size());
    // 
    // size_t bufferSize = jointOffsets.size() * sizeof(uint32_t);
    // 
    // PendingUpload upload = UploadBuffer(devCtx, uploadCtx.CommandBuffer, resource.Buffer,
    //     bufferSize,
    //     VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
    //     VMA_MEMORY_USAGE_GPU_ONLY,
    //     jointOffsets.data());
    // 
    // VkBufferDeviceAddressInfo addrInfo{ VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO };
    // addrInfo.buffer  = resource.Buffer.Buffer;
    // resource.Address = vkGetBufferDeviceAddress(devCtx.Device, &addrInfo);
    // 
    // uploadCtx.PendingUploads.push_back(upload);
    // 
    // return resource;


    SkinResource resource;

    // Allocates 'JOINTS'  not bytes.  
    PoolSpan<uint32_t> jointSpan = renderCtx.Bindless.SkinAllocator.Allocate(static_cast<uint32_t>(jointOffsets.size()));

    size_t byteSize = jointOffsets.size() * sizeof(uint32_t);
    uploadCtx.PendingUploads.push_back(UploadToBuffer(devCtx, uploadCtx.CommandBuffer,
        renderCtx.Bindless.SkinBuffer, jointSpan.Start * sizeof(uint32_t), byteSize, (void*)jointOffsets.data()));

    resource.SkinOffset  = jointSpan.Start;  // joint index, not bytes
    resource.JointCount  = static_cast<uint32_t>(jointOffsets.size());
    
    return resource;
}



}} // namespace Renderer::Upload


} // namespace SF
