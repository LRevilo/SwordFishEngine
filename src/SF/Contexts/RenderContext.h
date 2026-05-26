#pragma once
#include <volk.h>
#include <vk_mem_alloc.h>
#include <vector>
#include <atomic>

#include "SF/Maths/Maths.h"

#include "SF/Renderer/RendererTypes.h"
#include "SF/Contexts/DeviceContext.h"
#include "SF/Contexts/UploadContext.h"
#include "SF/Managers/GeometryManager.h"
#include "SF/Managers/TextureManager.h"
#include "SF/Managers/SkinManager.h"
#include "SF/Core/PoolAllocator.h"

#include "SF/Core/CachedMap.h"



#include "SF/Renderer/BindlessResource.h"

#include "SF/Renderer/GpuTimer.h"
#include "SF/Renderer/RenderPasses/MainRenderPass.h" 
#include "SF/Renderer/RenderPasses/DepthPreRenderPass.h"
#include "SF/Renderer/RenderPasses/ShadowRenderPass.h"
#include "SF/Renderer/RenderPasses/SelectionRenderPass.h" 

#include "SF/Renderer/RenderPasses/SkyboxRenderPass.h" 

#include "SF/Renderer/Debug/DebugRenderer.h"

namespace SF {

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
    uint32_t SkinID;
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
    uint32_t   SkyboxTextureID;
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


    SkyboxRenderPass    SkyboxPass; 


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

void ProcessTextureCommand (RenderContext& renderCtx, DeviceContext& devCtx, TextureCommand& cmd);  

void ProcessTextureCommands(RenderContext& renderCtx, DeviceContext& devCtx);  

void ProcessSkinCommand(RenderContext& renderCtx, UploadContext& uploadCtx, DeviceContext& devCtx, SkinCommand& cmd);

void ProcessSkinCommands(RenderContext& renderCtx, UploadContext& uploadCtx, DeviceContext& devCtx);


void RegisterTexture(RenderContext& renderCtx, DeviceContext& devCtx, size_t index);







void ResizeRenderedFrame(RenderContext& renderCtx, PresentContext& present,
    DeviceContext& devCtx, RenderedFrameData* renderedFrame);      

    
void Begin(RenderContext& renderCtx, DeviceContext& devCtx, SceneData* data,
           FrameContext* frameCtx, RenderedFrameData* renderedFrame, 
           uint32_t frameContextIndex);



void RenderSceneBatches(RenderContext& renderCtx, DeviceContext& devCtx,
                        SceneData* data, FrameContext* frameCtx,
                        RenderedFrameData* renderedFrame,
                        uint32_t frameContextIndex);

void End    (RenderContext& renderCtx, FrameContext* frameCtx, RenderedFrameData* renderedFrame);
void Submit (RenderContext& renderCtx, FrameContext* frameCtx, RenderedFrameData* renderedFrame);

}}// namespace Renderer::Render       

} // namespace SF
