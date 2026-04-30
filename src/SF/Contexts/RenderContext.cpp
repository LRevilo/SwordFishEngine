#include "SF/Contexts/RenderContext.h"
#include "SF/Contexts/PresentContext.h"
#include "SF/Contexts/SceneContext.h" 
#include "SF/Renderer/RenderUtils.h"
#include "SF/Renderer/ShaderUtils.h"
#include "SF/Renderer/RenderConstants.h"   
#include "SF/Core/Timer.h"  

#include "SF/Core/Log.h"   

#include "SF/Renderer/RenderFlags.h"

#include <cstring>
#include <iostream>

namespace SF {

// ---------------------------------------------------------------------------
// Internal helpers
// ---------------------------------------------------------------------------

namespace {

// --- INIT ---
void CreateCommandInfrastructure_(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev) {
    // Main command pool — reset individual buffers per frame
    VkCommandPoolCreateInfo poolInfo{ VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
    poolInfo.flags            = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    poolInfo.queueFamilyIndex = dev.QueueFamilies.GraphicsFamily.value();

    if (VK_OK(vkCreateCommandPool(dev.Device, &poolInfo, nullptr, &ctx.CommandPool))) {
        VkCommandPool p = ctx.CommandPool;
        VkDevice      d = dev.Device;
        ctx.Deletions.PushFunction([d, p]() { vkDestroyCommandPool(d, p, nullptr); });
    }
}

void CreateFrameSlots_(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev) { 
    const uint32_t frameCount = ctx.FrameContextCount;

    VkFenceCreateInfo fenceInfo{ VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT; // Start signalled so first wait doesn't block

    VkCommandBufferAllocateInfo allocInfo{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
    allocInfo.commandPool        = ctx.CommandPool;
    allocInfo.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandBufferCount = 1;


    uint32_t width  = ctx.TargetWidth.load(std::memory_order_acquire);
    uint32_t height = ctx.TargetHeight.load(std::memory_order_acquire);
    VkExtent3D extent = { std::max(width, 1u), std::max(height, 1u), 1 };


    ctx.FrameContexts.resize(frameCount);

    for (uint32_t i = 0; i < frameCount; i++) {

        VK_CHECK(vkCreateFence(dev.Device, &fenceInfo, nullptr, &ctx.FrameContexts[i].Fence));
        VK_CHECK(vkAllocateCommandBuffers(dev.Device, &allocInfo, &ctx.FrameContexts[i].CommandBuffer));
    }

    // Register deletion entry for all depth images 
    // Register fences for deletion — command buffers are freed with the pool
    ctx.Deletions.PushFunction([&ctx, &dev]() { 
        for (uint32_t i = 0; i < ctx.FrameContexts.size(); i++) {
            if (ctx.FrameContexts[i].Fence != VK_NULL_HANDLE) { 
                vkDestroyFence(dev.Device, ctx.FrameContexts[i].Fence, nullptr); 
            }
        }

    });


}

void CreateTimelineSemaphore_(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev) {
    VkSemaphoreTypeCreateInfo typeInfo{ VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO };
    typeInfo.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
    typeInfo.initialValue  = 0;

    VkSemaphoreCreateInfo semInfo{ VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
    semInfo.pNext = &typeInfo;

    if (VK_OK(vkCreateSemaphore(dev.Device, &semInfo, nullptr, &ctx.TimelineSemaphore))) {
        VkSemaphore s = ctx.TimelineSemaphore;
        VkDevice    d = dev.Device;
        ctx.Deletions.PushFunction([d, s]() { vkDestroySemaphore(d, s, nullptr); });
    }
}







// ------

void FreeDescriptorSet_(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev, VkDescriptorSet& set) {
    if (set == VK_NULL_HANDLE || ctx.DescriptorPool == VK_NULL_HANDLE) return;
    vkFreeDescriptorSets(dev.Device, ctx.DescriptorPool, 1, &set);
    set = VK_NULL_HANDLE;
}


void FreeGeometryAndTextures_(Renderer::RenderContext& renderCtx, Renderer::DeviceContext& devCtx)
{
    // Drain any unprocessed geometry commands
    GeometryPacket geoPacket;
    while (renderCtx.Geometry.GetNextCommandPacket(geoPacket)) {
        for (auto& cmd : geoPacket.Commands) {
            if (std::holds_alternative<GeometryCommands::Ready>(cmd)) {
                auto& task = std::get<GeometryCommands::Ready>(cmd);
                for (auto& res : task.Pending->Resources.Geometry) {
                    //DeallocateBuffer(devCtx, res.VertexBuffer);
                    //DeallocateBuffer(devCtx, res.IndexBuffer);
                }
            }
        }
    }

    // Drain any unprocessed texture commands
    TexturePacket texPacket;
    while (renderCtx.Textures.GetNextCommandPacket(texPacket)) {
        for (auto& cmd : texPacket.Commands) {
            if (std::holds_alternative<TextureCommands::Ready>(cmd)) {
                auto& task = std::get<TextureCommands::Ready>(cmd);
                for (auto& res : task.Pending->Resources.Textures) {
                    if (res.GPUImage.Image != VK_NULL_HANDLE) {
                        DeallocateImage(devCtx, res.GPUImage);
                    }
                }
            }
        }
    }

    // Free all geometry (Bindless geometry now)
    for (uint32_t i = 0; i < renderCtx.Geometry.Size(); i++)
    {
        // if (!renderCtx.Geometry.Exists(i)) continue;
        // GeometryResource& res = renderCtx.Geometry.Get(i);
        // if (res.VertexBuffer.Buffer != VK_NULL_HANDLE)
        //     DeallocateBuffer(devCtx, res.VertexBuffer);
        // if (res.IndexBuffer.Buffer != VK_NULL_HANDLE)
        //     DeallocateBuffer(devCtx, res.IndexBuffer);
    }

    // Free all textures
    for (uint32_t i = 0; i < renderCtx.Textures.Size(); i++)
    {
        if (!renderCtx.Textures.Exists(i)) continue;
        TextureResource& res = renderCtx.Textures.Get(i);
        if (res.DescriptorSet != VK_NULL_HANDLE)
            FreeDescriptorSet_(renderCtx, devCtx, res.DescriptorSet);
        if (res.GPUImage.Image != VK_NULL_HANDLE)
            DeallocateImage(devCtx, res.GPUImage);
    } 


    //for (uint32_t i = 0; i < renderCtx.Skins.Size(); i++)
    //{
    //    if (!renderCtx.Skins.Exists(i)) continue;
    //    SkinResource& res = renderCtx.Skins.Get(i);
    //    if (res.Buffer.Buffer != VK_NULL_HANDLE)
    //         DeallocateBuffer(devCtx, res.Buffer);
    //}
}


} // anonymous namespace


namespace Renderer { namespace Render {
// ---------------------------------------------------------------------------
// Public API - Init / Destroy
// ---------------------------------------------------------------------------

void InitContext(RenderContext& ctx, DeviceContext& dev, VkFormat swapchainFormat) {
    ctx.Queue = dev.RenderQueue;   
    
    Renderer::InitImmediateContext(ctx.Immediate, dev, dev.RenderQueue, dev.QueueFamilies.GraphicsFamily.value());
        ctx.Deletions.PushFunction([&ctx, &dev]() {
        Renderer::DestroyImmediateContext(ctx.Immediate, dev);
    });


    ctx.SwapchainImageFormat = swapchainFormat;

    CreateCommandInfrastructure_(ctx, dev);
    CreateFrameSlots_(ctx, dev);
    CreateTimelineSemaphore_(ctx, dev);
    //CreateDescriptorPool_(ctx, dev);    


    //AllocateGeometryBuffers_(ctx, dev);
    //
    //CreateBindlessResources_(ctx, dev);    



    // must go after create bindless
    //CreateMeshPipeline_(ctx, dev); 
    //BuildAllPipelines(ctx, dev);  
    // Pipelines now handled by 'RenderPasses'

    Bindless::Init(ctx.Bindless, ctx, dev); 
    
    ctx.MainPass.Init(ctx, dev, ctx.FrameContextCount);
    ctx.ShadowPass.Init(ctx, dev, ctx.FrameContextCount);
    ctx.DepthPrePass.Init(ctx, dev, ctx.FrameContextCount);

    LOG("SelectionPass INIT"); 
    ctx.SelectionPass.Init(ctx, dev, ctx.FrameContextCount);
    LOG("SelectionPass INIT Complete"); 
    
    // Wire pass connections
    ctx.MainPass.ShadowMaps         = &ctx.ShadowPass.ShadowMaps;
    ctx.MainPass.DepthPrePassImages = nullptr;// &ctx.DepthPrePass.DepthImages;

    ctx.DebugRender.Init(ctx, dev);


    ctx.Timer.Init(dev.Device, dev.PhysicalDevice, ctx.FrameContextCount);
}

void DestroyContext(RenderContext& ctx, DeviceContext& dev) { 
    LOG("DestroyContext Render"); 
    // destroy all pipelines on shutdown    




    Bindless::Destroy(ctx.Bindless, ctx, dev); 


    ctx.DebugRender.Destroy(dev);  
    
    ctx.Timer.Destroy(dev.Device);

    
    ctx.MainPass.Destroy(dev);
    ctx.ShadowPass.Destroy(dev);
    ctx.DepthPrePass.Destroy(dev);

 
    ctx.SelectionPass.Destroy(dev);
 

    FreeGeometryAndTextures_(ctx,dev);  
    ctx.Deletions.Flush();  
}  




void ProcessGeometryCommand(RenderContext& renderCtx, UploadContext& uploadCtx,  DeviceContext& devCtx, GeometryCommand& cmd)
{
    if (std::holds_alternative<GeometryCommands::Ready>(cmd))
    {
        auto& task = std::get<GeometryCommands::Ready>(cmd);
        auto& span = task.Pending->Info.GeometrySpan;

        // Memcopy resources into the reserved span
        for (uint32_t i = 0; i < span.Count; i++) { 
            renderCtx.Geometry.Get(span.Start + i) = std::move(task.Pending->Resources.Geometry[i]); 
            renderCtx.Geometry.Get(span.Start + i).Ready = true;
        }
            
        // Signal that geometry is done
        task.Pending->DecrementPending();

        LOG("[Render] Geometry ready at span [{}, {}]", span.Start, span.Count);
    }
    else if (std::holds_alternative<GeometryCommands::Destroy>(cmd))
    {
        auto& task = std::get<GeometryCommands::Destroy>(cmd);
        auto& span = task.Pending->Info.GeometrySpan;
        for (uint32_t i = 0; i < span.Count; i++)
        {
            GeometryResource& res = renderCtx.Geometry.Get(span.Start + i);
            uploadCtx.GeometryFreeQueue.push(res);
            res = {};
        }
        renderCtx.Geometry.AddRecycle(span);
        LOG("[Render] Geometry destroyed at span [{}, {}]", span.Start, span.Count);
    }
}

void ProcessGeometryCommands(RenderContext& renderCtx, UploadContext& uploadCtx,  DeviceContext& devCtx)
{
    GeometryPacket packet;
    while (renderCtx.Geometry.GetNextCommandPacket(packet))
        for (auto& cmd : packet.Commands)
            ProcessGeometryCommand(renderCtx, uploadCtx, devCtx, cmd);
}

void ProcessTextureCommand(RenderContext& renderCtx, DeviceContext& devCtx, TextureCommand& cmd)
{
    if (std::holds_alternative<TextureCommands::Ready>(cmd))
    {
        auto& task = std::get<TextureCommands::Ready>(cmd);
        auto& span = task.Pending->Info.TextureSpan;

        for (uint32_t i = 0; i < span.Count; i++)
        {
            renderCtx.Textures.Get(span.Start + i) = std::move(task.Pending->Resources.Textures[i]);
            RegisterTexture(renderCtx, devCtx, span.Start + i);
            renderCtx.Textures.Get(span.Start + i).Ready = true;
        }
       // Signal that texture is done
        task.Pending->DecrementPending();

        LOG("[Render] Textures ready at span [{}, {}]", span.Start, span.Count);
    }
    else if (std::holds_alternative<TextureCommands::Destroy>(cmd))
    {
        auto& task = std::get<TextureCommands::Destroy>(cmd);
        auto& span = task.Pending->Info.TextureSpan;

        for (uint32_t i = 0; i < span.Count; i++)
        {
            TextureResource& res = renderCtx.Textures.Get(span.Start + i);
            if (res.DescriptorSet != VK_NULL_HANDLE)
                FreeDescriptorSet_(renderCtx, devCtx, res.DescriptorSet);
            if (res.GPUImage.Image != VK_NULL_HANDLE)
                DeallocateImage(devCtx, res.GPUImage);
            res = {};
        }

        renderCtx.Textures.AddRecycle(span);
        LOG("[Render] Textures destroyed at span [{}, {}]", span.Start, span.Count);
    }
}

void ProcessTextureCommands(RenderContext& renderCtx, DeviceContext& devCtx)
{
    TexturePacket packet;
    while (renderCtx.Textures.GetNextCommandPacket(packet))
        for (auto& cmd : packet.Commands)
            ProcessTextureCommand(renderCtx, devCtx, cmd);
}


void ProcessSkinCommand(RenderContext& renderCtx, UploadContext& uploadCtx, DeviceContext& devCtx, SkinCommand& cmd)
{
    if (std::holds_alternative<SkinCommands::Ready>(cmd))
    {
        auto& task = std::get<SkinCommands::Ready>(cmd);
        auto& span = task.Pending->Info.SkinSpan;

        for (uint32_t i = 0; i < span.Count; i++){
            renderCtx.Skins.Get(span.Start + i) = std::move(task.Pending->Resources.Skins[i]);
            renderCtx.Skins.Get(span.Start + i).Ready = true;   
        }
        task.Pending->DecrementPending();
    }
    else if (std::holds_alternative<SkinCommands::Destroy>(cmd))
    {
        auto& task = std::get<SkinCommands::Destroy>(cmd);
        auto& span = task.Pending->Info.SkinSpan;

        for (uint32_t i = 0; i < span.Count; i++)
        {
            SkinResource& res = renderCtx.Skins.Get(span.Start + i);
            uploadCtx.SkinFreeQueue.push(res);
            res = {};
        }

        renderCtx.Skins.AddRecycle(span);
    }
}

void ProcessSkinCommands(RenderContext& renderCtx, UploadContext& uploadCtx, DeviceContext& devCtx)
{
    SkinPacket packet;
    while (renderCtx.Skins.GetNextCommandPacket(packet))
        for (auto& cmd : packet.Commands)
            ProcessSkinCommand(renderCtx,  uploadCtx, devCtx, cmd);
}




void RegisterTexture(RenderContext& ctx, DeviceContext& dev, size_t index)
{
    TextureResource& tex = ctx.Textures.Get(index);

    VkDescriptorImageInfo imageInfo{};
    imageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    imageInfo.imageView   = tex.GPUImage.ImageView;

    VkWriteDescriptorSet write{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
    write.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write.dstSet          = ctx.Bindless.Set;
    write.dstBinding      = (uint32_t)BindlessResource::StaticBindingSlot::Textures;
    write.dstArrayElement = (uint32_t)index;
    write.descriptorCount = 1;
    write.descriptorType  = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
    write.pImageInfo      = &imageInfo;

    vkUpdateDescriptorSets(dev.Device, 1, &write, 0, nullptr);
    LOG("RegisterTexture at index {}", index);
}











void ResizeRenderedFrame(RenderContext& ctx, PresentContext& present,
    DeviceContext& dev, RenderedFrameData* renderedFrame)
{   




    uint32_t width  = ctx.TargetWidth.load(std::memory_order_acquire);
    uint32_t height = ctx.TargetHeight.load(std::memory_order_acquire);
    if (width == 0 || height == 0) return;

    VkExtent3D extent = { width, height, 1 };

    // Resize color image if needed
    bool colorNeedsResize = renderedFrame->Frame.Extent.width  != width ||
                            renderedFrame->Frame.Extent.height != height;
    if (colorNeedsResize) { 







        VkFormat format = renderedFrame->Frame.Format;
        DeallocateImage(dev, renderedFrame->Frame);
        VkImageUsageFlags usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
                                  VK_IMAGE_USAGE_SAMPLED_BIT          |
                                  VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
        renderedFrame->Frame = AllocateImage(dev, extent, format, usage);

        // Update present thread descriptor set
        VkDescriptorImageInfo imageInfo{};
        imageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        imageInfo.imageView   = renderedFrame->Frame.ImageView;
        imageInfo.sampler     = present.Sampler;
        VkWriteDescriptorSet write{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
        write.dstSet          = renderedFrame->WarpDescriptorSet;
        write.dstBinding      = 0;
        write.descriptorCount = 1;
        write.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        write.pImageInfo      = &imageInfo;
        vkUpdateDescriptorSets(dev.Device, 1, &write, 0, nullptr);
    }
}





void Begin(RenderContext& ctx, DeviceContext& dev,
           SceneData* data, FrameContext* frame,
           RenderedFrameData* renderedFrame,
           uint32_t frameContextIndex)
{   

    uint32_t previousFrameContextIndex = (frameContextIndex + ctx.FrameContextCount - 1) % ctx.FrameContextCount;




    vkResetFences(dev.Device, 1, &frame->Fence);
    vkResetCommandBuffer(frame->CommandBuffer, 0);

    VkCommandBufferBeginInfo beginInfo{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(frame->CommandBuffer, &beginInfo);

    if (data)
    {
        // --- FrameData UBO ---
        FrameData* frameData = (FrameData*)ctx.Bindless.FrameDataBuffers[frameContextIndex].pMappedData;
        frameData->ViewMatrix           = data->ViewMatrix;
        frameData->ProjectionMatrix     = data->ProjectionMatrix;
        frameData->ViewProjectionMatrix = data->ProjectionMatrix * data->ViewMatrix;
        frameData->CameraPosition       = Maths::Vec4(data->CameraPos, 0.f);
        frameData->LightPosition        = Maths::Vec4(2.0f, 20.f, 2.f, 0.f);
        frameData->LightColor           = Maths::Vec4(1.0f);
        frameData->FrameContextIndex    = frameContextIndex;
        frameData->DeltaTime            = data->DeltaTime;
        frameData->TotalTime            = (float)data->TotalTime;
        frameData->_pad                 = 0;

        // // --- Dirty transforms ---
        // Maths::Mat4* transformBuffer = (Maths::Mat4*)ctx.Bindless.TransformBuffers[frameContextIndex].pMappedData;
        // for (auto& dirty : data->DirtyTransforms)
        //     transformBuffer[dirty.InstanceID] = dirty.Transform;
        Maths::Mat4* transformBuffer = (Maths::Mat4*)ctx.Bindless.TransformBuffers[frameContextIndex].pMappedData;
        for (uint32_t i = 0; i < data->DirtyInstanceTransformIDs.size(); i++) {
            transformBuffer[data->DirtyInstanceTransformIDs[i]] = data->DirtyInstanceTransforms[i].ToMat4(); 
        }


        // --- Dirty materials ---
        // uint8_t* materialBuffer = (uint8_t*)ctx.Bindless.MaterialBuffers[frameContextIndex].pMappedData;
        // for (auto& dirty : data->DirtyMaterials)
        //     dirty.Data.Visit([&](auto& mat) {
        //         memcpy(materialBuffer + dirty.InstanceByteOffset, &mat, sizeof(mat));
        //     });
        uint8_t* materialBuffer = (uint8_t*)ctx.Bindless.MaterialBuffers[frameContextIndex].pMappedData;
        for (uint32_t i = 0; i < data->DirtyInstanceMaterialSpans.size(); i++) {
            memcpy(materialBuffer + data->DirtyInstanceMaterialSpans[i].Start, 
                   data->DirtyInstanceMaterialBytes[i].Data, 
                   data->DirtyInstanceMaterialSpans[i].Count);
        }

        auto& batches = data->Batches;
        // Sort for gpu cache friendlyness - causes massive stuttering at high counts 
        // fix after if gpu cache locality becomes an issue

        //std::sort(batches.Objects.begin(), batches.Objects.end(),
        //    [](const SceneObject& a, const SceneObject& b)
        //    {
        //        uint32_t pA = a.PipelineID();
        //        uint32_t pB = b.PipelineID();
        //        if (pA != pB) return pA < pB;
        //        return a.GeometryID < b.GeometryID;
        //    });  



        ctx.DepthPrePass.Clear();
        ctx.ShadowPass.Clear(); 

        // Set pass GPU buffers for this frame context 
        ctx.MainPass.Clear();
        ctx.MainPass.InstanceIDBuffer = &ctx.Bindless.MainInstanceIDListBuffers[frameContextIndex];
        ctx.MainPass.IndirectBuffer   = &ctx.Bindless.IndirectDrawBuffers[frameContextIndex];
        ctx.MainPass.ColorOutput      = &renderedFrame->Frame; // main pass renders to this 


        ctx.SelectionPass.Clear();
        ctx.SelectionPass.InstanceIDBuffer = &ctx.Bindless.SelectionInstanceIDListBuffers[frameContextIndex]; 
        ctx.SelectionPass.IndirectBuffer   = &ctx.Bindless.IndirectDrawBuffers[frameContextIndex];
        ctx.SelectionPass.ColorOutput      = &renderedFrame->Frame; 
       
 
        //ctx.DepthPrePass.InstanceIDBuffer = &ctx.Bindless.PrePassInstanceIDListBuffers[frameContextIndex];
        //ctx.DepthPrePass.IndirectBuffer   = &ctx.Bindless.IndirectDrawBuffers[frameContextIndex];
        //ctx.DepthPrePass.ColorOutput      = &renderedFrame->Frame;
        // only used for resizing

        ctx.DebugRender.ColorOutput = &renderedFrame->Frame;
        ctx.DebugRender.DepthOutput = &ctx.MainPass.DepthImages[frameContextIndex]; 

       
        



        // ctx.ShadowPass.Resize(ctx, dev, frameContextIndex, width, height);
        // ctx.DepthPrePass.Resize(ctx, dev, frameContextIndex, width, height);
        RenderableObject* ssbo = (RenderableObject*)ctx.Bindless.RenderableObjectBuffers[frameContextIndex].pMappedData;
        
        uint32_t ssboOffset = 0;
        
        for (uint32_t i = 0; i < batches.Objects.size(); i++)
        {
            const SceneObject& obj = batches.Objects[i];
        
            bool inMain   = obj.RenderFlags & RenderFlags::MAIN_FRUSTUM;
            bool inShadow = (obj.RenderFlags & RenderFlags::SHADOW_FRUSTUM) &&
                            (obj.RenderFlags & RenderFlags::CAST_SHADOWS); 
                            
            bool inSelection =  RenderFlags::IsHighlighted(obj.RenderFlags); 

        
            GeometryResource& geo = ctx.Geometry.Get(obj.GeometryID);
            if (!geo.Ready) continue;
        
            // Write object to SSBO — shared across all passes
            ssbo[ssboOffset].VertexByteOffset   = geo.VertexByteOffset;
            ssbo[ssboOffset].MaterialByteOffset = obj.MaterialByteOffset;
            ssbo[ssboOffset].TransformID        = obj.TransformID;
            ssbo[ssboOffset].SkinID             = INVALID_ID;

            if (ctx.Skins.Exists(obj.SkinID))
            {
                SkinResource& skin = ctx.Skins.Get(obj.SkinID);
                if (skin.Ready) { 
                    //LOG("SkinID={} Ready={} SkinOffset={} JointCount={}", obj.SkinID, skin.Ready, skin.SkinOffset, skin.JointCount);
                    ssbo[ssboOffset].SkinID = skin.SkinOffset; 
                }
            }
        
            // Route to passes
            if (inMain)   {  
                //uint32_t depthKey = ObjectHeader::Pack(obj.VertexType, 0, 0, 0);
                //ctx.DepthPrePass.AddInstance(ctx, dev, depthKey, obj.GeometryID, ssboOffset);     
                                            
                ctx.MainPass.AddInstance(ctx, dev, obj.PipelineID(), obj.GeometryID, ssboOffset);
            }
            if (inSelection) {
                uint32_t pipelineKey = ObjectHeader::Pack(obj.VertexType,0,0,0);
                ctx.SelectionPass.AddInstance(ctx, dev, pipelineKey, obj.GeometryID, ssboOffset);    
            }
            if (inShadow) {
                uint32_t pipelineKey = ObjectHeader::Pack(obj.VertexType,0,0,0);
                ctx.ShadowPass.AddInstance(ctx, dev, pipelineKey, obj.GeometryID, ssboOffset);
            }
            // Depth pre-pass stub:
            // if (inMain)
            //     ctx.DepthPrePass.Instances[ctx.DepthPrePass.GetOrAddPipeline(obj.VertexType)].push_back(ssboOffset);
        
            ssboOffset++;
        }
        
        data->LastFrameContextBit = (1 << frameContextIndex);
    }

    // --- Memory barrier — ensure all CPU writes are visible to shaders ---
    VkMemoryBarrier barrier{ VK_STRUCTURE_TYPE_MEMORY_BARRIER };
    barrier.srcAccessMask = VK_ACCESS_HOST_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    vkCmdPipelineBarrier(frame->CommandBuffer,
        VK_PIPELINE_STAGE_HOST_BIT,
        VK_PIPELINE_STAGE_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
        0, 1, &barrier, 0, nullptr, 0, nullptr); 


    Renderer::TransitionImageLayout(
    frame->CommandBuffer,
    renderedFrame->Frame.Image,
    VK_IMAGE_LAYOUT_UNDEFINED,
    VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);    



}

void RenderSceneBatches(RenderContext& ctx, DeviceContext& dev,
                        SceneData* data, FrameContext* frame,
                        RenderedFrameData* renderedFrame,
                        uint32_t frameContextIndex)
{
    if (!data) return;


    vkCmdBindIndexBuffer(frame->CommandBuffer,
        ctx.Bindless.GeometryIndexBuffer.Buffer, 0, VK_INDEX_TYPE_UINT32);

    vkCmdBindDescriptorSets(frame->CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
        ctx.Bindless.PipelineLayout, 0, 1, &ctx.Bindless.Set, 0, nullptr);

    vkCmdBindDescriptorSets(frame->CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
        ctx.Bindless.PipelineLayout, 1, 1, &ctx.Bindless.FrameDataSets[frameContextIndex], 0, nullptr);

    uint32_t commandOffset = 0;



    ctx.Timer.Reset(frame->CommandBuffer,frameContextIndex); 


    // ctx.Timer.Begin(frame->CommandBuffer,frameContextIndex, (uint32_t)GpuTimerSlot::DepthPrePass);
    // ctx.DepthPrePass.Record(ctx, dev, frame, frameContextIndex, commandOffset);
    // ctx.Timer.End(frame->CommandBuffer,frameContextIndex, (uint32_t)GpuTimerSlot::DepthPrePass);

    ctx.Timer.Begin(frame->CommandBuffer,frameContextIndex, (uint32_t)GpuTimerSlot::MainPass);
    ctx.MainPass.Record(ctx, dev, frame, frameContextIndex, commandOffset);
    ctx.Timer.End(frame->CommandBuffer,frameContextIndex, (uint32_t)GpuTimerSlot::MainPass);   

    ctx.SelectionPass.Record(ctx, dev, frame, frameContextIndex, commandOffset);

    ctx.DebugRender.RecordAABBs(ctx,dev, frame, frameContextIndex, data->DebugAABBs);

    ctx.Timer.SetReady(frameContextIndex); // last thing, after all End calls
    // ctx.ShadowPass.Record(ctx, dev, frame, frameContextIndex, commandOffset);
    // ctx.DepthPrePass.Record(ctx, dev, frame, frameContextIndex, commandOffset);
}









void End(RenderContext& ctx, FrameContext* frame, RenderedFrameData* renderedFrame)
{

    Renderer::TransitionImageLayout(
        frame->CommandBuffer,
        renderedFrame->Frame.Image,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    VK_CHECK(vkEndCommandBuffer(frame->CommandBuffer));
}

void Submit(RenderContext& ctx, FrameContext* frame, RenderedFrameData* renderedFrame)
{
    VkTimelineSemaphoreSubmitInfo timelineInfo{ VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO };
    timelineInfo.signalSemaphoreValueCount = 1;
    timelineInfo.pSignalSemaphoreValues    = &renderedFrame->FrameSyncID;

    VkSubmitInfo submitInfo{ VK_STRUCTURE_TYPE_SUBMIT_INFO };
    submitInfo.pNext                = &timelineInfo;
    submitInfo.commandBufferCount   = 1;
    submitInfo.pCommandBuffers      = &frame->CommandBuffer;
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores    = &ctx.TimelineSemaphore;

    VK_CHECK(vkQueueSubmit(ctx.Queue, 1, &submitInfo, frame->Fence)); 

    //ctx.Timer.NotifySubmitted();
}


}} // End namespace Renderer::Render







} // namespace SF
