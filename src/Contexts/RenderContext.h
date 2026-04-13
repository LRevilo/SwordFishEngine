#pragma once
#include <volk.h>
#include <vk_mem_alloc.h>
#include <vector>
#include <atomic>

#include "Maths.h"

#include "RendererTypes.h"
#include "DeviceContext.h"
#include "UploadContext.h"
#include "GeometryManager.h"
#include "TextureManager.h"
#include "SkinManager.h"
#include "PoolAllocator.h"

#include "CachedMap.h"



#include "BindlessResource.h"

#include "GpuTimer.h"
#include "MainRenderPass.h" 
#include "DepthPreRenderPass.h"
#include "ShadowRenderPass.h"
#include "SelectionRenderPass.h" 

#include "DebugRenderer.h"

struct SceneData; 
struct SceneObject;

namespace Renderer {  
    
struct PresentContext; 
// ---------------------------------------------------------------------------
// RenderContext
// ---------------------------------------------------------------------------
// Owns all resources used exclusively by the render thread.
// Must only be accessed from the render thread after Init, except for
// GraphicsQueue which must not be touched from the present thread.
//
// Depends on: DeviceContext (read-only after device init)
// --------------------------------------------------------------------------- 


static constexpr uint32_t FRAME_CONTEXT_COUNT = 3;


struct RenderableObject
{
    uint32_t VertexByteOffset;
    uint32_t MaterialByteOffset;
    uint32_t TransformID;
    uint32_t BoneCount;
    uint64_t SkinAddress;
};

struct FrameData
{
    Maths::Mat4  ViewMatrix;
    Maths::Mat4  ProjectionMatrix;
    Maths::Mat4  ViewProjectionMatrix;
    Maths::Vec4  CameraPosition;
    Maths::Vec4  LightPosition;
    Maths::Vec4  LightColor;
    uint32_t   FrameContextIndex;
    float      DeltaTime;
    float      TotalTime;
    uint32_t   _pad;
};






struct RenderContext
{
    uint32_t FrameContextCount = FRAME_CONTEXT_COUNT;  // changeable at init

    VkQueue       Queue       = VK_NULL_HANDLE;
    VkCommandPool CommandPool = VK_NULL_HANDLE;

    VkSemaphore TimelineSemaphore = VK_NULL_HANDLE;

    std::vector<FrameContext>    FrameContexts;
    
    //std::vector<AllocatedImage>  DepthImages;
    // now in Main Render Pass

    
    BindlessResource Bindless;

    VkDescriptorPool DescriptorPool     = VK_NULL_HANDLE;
    VkFormat         SwapchainImageFormat = VK_FORMAT_UNDEFINED;



    // Passes — own their resources and pipelines
    MainRenderPass      MainPass;
    ShadowRenderPass    ShadowPass;
    DepthPreRenderPass  DepthPrePass;
    SelectionRenderPass SelectionPass;



    GeometryManager  Geometry;
    TextureManager   Textures;
    SkinManager      Skins;






    std::atomic<bool> bNeedsResize { false };
    std::atomic<int>  TargetWidth  { 0 };
    std::atomic<int>  TargetHeight { 0 };

    ImmediateContext Immediate;
    DeletionQueue    Deletions;

    GpuTimer Timer;
    DebugRenderer DebugRender;
}; 


}


namespace Renderer {namespace Render {
// ---------------------------------------------------------------------------
// Init / Destroy
// ---------------------------------------------------------------------------

void InitContext(
    RenderContext& ctx,
    DeviceContext& dev,
    VkFormat swapchainFormat
);

void DestroyContext(RenderContext& ctx, DeviceContext& dev);


void ProcessGeometryCommand(RenderContext& renderCtx, UploadContext& uploadCtx,  DeviceContext& devCtx, GeometryCommand& cmd);

void ProcessGeometryCommands(RenderContext& renderCtx, UploadContext& uploadCtx,  DeviceContext& devCtx);  

void ProcessTextureCommand (RenderContext& ctx, DeviceContext& dev, TextureCommand& cmd);  

void ProcessTextureCommands(RenderContext& ctx, DeviceContext& dev);  

void ProcessSkinCommand(RenderContext& renderCtx, DeviceContext& devCtx, SkinCommand& cmd);

void ProcessSkinCommands(RenderContext& renderCtx, DeviceContext& devCtx);


void RegisterTexture(RenderContext& ctx, DeviceContext& dev, size_t index);







void ResizeRenderedFrame(RenderContext& ctx, PresentContext& present,
    DeviceContext& dev, RenderedFrameData* renderedFrame);      

    
void Begin(RenderContext& ctx, DeviceContext& dev, SceneData* data,
           FrameContext* frame, RenderedFrameData* renderedFrame, 
           uint32_t frameContextIndex);



void RenderSceneBatches(RenderContext& ctx, DeviceContext& dev,
                        SceneData* data, FrameContext* frame,
                        RenderedFrameData* renderedFrame,
                        uint32_t frameContextIndex);

void End    (RenderContext& ctx, FrameContext* frame, RenderedFrameData* renderedFrame);
void Submit (RenderContext& ctx, FrameContext* frame, RenderedFrameData* renderedFrame);

}}// namespace Renderer::Render       