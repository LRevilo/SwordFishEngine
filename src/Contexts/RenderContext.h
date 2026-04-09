#pragma once
#include <volk.h>
#include <vk_mem_alloc.h>
#include <vector>
#include <atomic>

#include <glm/glm.hpp>

#include "RendererTypes.h"
#include "DeviceContext.h"
#include "UploadContext.h"
#include "GeometryManager.h"
#include "TextureManager.h"
#include "SkinManager.h"
#include "PoolAllocator.h"

#include "CachedMap.h"


#include "GpuTimer.h"
#include "MainRenderPass.h" 
#include "DepthPreRenderPass.h"
#include "ShadowRenderPass.h"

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
    glm::mat4  ViewMatrix;
    glm::mat4  ProjectionMatrix;
    glm::mat4  ViewProjectionMatrix;
    glm::vec4  CameraPosition;
    glm::vec4  LightPosition;
    glm::vec4  LightColor;
    uint32_t   FrameContextIndex;
    float      DeltaTime;
    float      TotalTime;
    uint32_t   _pad;
};

struct BindlessResource
{   
    
    static constexpr uint32_t MAX_TEXTURES           = 1024;
    static constexpr uint32_t MAX_SAMPLERS           = 32;
    static constexpr uint32_t MAX_TRANSFORMS         = 1'000'000;  // 12MB per frame
    static constexpr uint32_t MAX_MATERIAL_BUFFER_MB = 64;       // 16MB per frame
    static constexpr uint32_t MAX_SCENE_OBJECTS      = 1'000'000;  // ~4MB per frame
    static constexpr uint32_t MAX_DRAW_COMMANDS      = 65536;


    struct PaddedAddress
    {
        VkDeviceAddress address { 0 };
        uint64_t        _pad    { 0 };
    };  

    enum class StaticBindingSlot : uint32_t
    {
        AddressTable = 0,
        Samplers     = 1,
        Textures     = 2,
    };

    enum class FrameBindingSlot : uint32_t
    {
        FrameData = 0,
    };


    enum class PerFrameAddressSlot : uint32_t
    {
        Transforms,            
        Materials,             
        RenderableObjects,     
        MainInstanceIDs,
        PrePassInstanceIDs,       
        ShadowInstanceIDs,     
        TransparentInstanceIDs,
        Count                 
    };
    
    enum class StaticAddressSlot : uint32_t
    {
        VertexBuffer = 0,
        IndexBuffer  = 1,
        Count        = 2
    };




    VkPipelineLayout PipelineLayout = VK_NULL_HANDLE;  // shared layout for all bindless pipelines

    
    // Samplers — never change
    VkSampler Samplers[MAX_SAMPLERS] = {};
    uint32_t  SamplerCount          = 0;

    // Static descriptor set — address table + samplers + textures
    VkDescriptorPool      Pool        = VK_NULL_HANDLE;
    VkDescriptorSetLayout Layout      = VK_NULL_HANDLE;
    VkDescriptorSet       Set         = VK_NULL_HANDLE;

    // Per frame context descriptor set — FrameData UBO
    VkDescriptorSetLayout FrameDataLayout = VK_NULL_HANDLE;
    std::vector<VkDescriptorSet> FrameDataSets;

    // Per frame context buffers
    std::vector<AllocatedBuffer> TransformBuffers;
    std::vector<AllocatedBuffer> MaterialBuffers;
    std::vector<AllocatedBuffer> FrameDataBuffers;


    std::vector<AllocatedBuffer> RenderableObjectBuffers;
    std::vector<AllocatedBuffer> IndirectDrawBuffers;    // shared across all passes, partitioned by offset          


    std::vector<AllocatedBuffer> MainInstanceIDListBuffers;   
    std::vector<AllocatedBuffer> PrePassInstanceIDListBuffers;
    std::vector<AllocatedBuffer> ShadowInstanceIDListBuffers; // per frame context
    std::vector<AllocatedBuffer> TransparentInstanceIDListBuffers; // per frame context

    // Address table — single buffer, written once at init
    AllocatedBuffer AddressBuffer;
};

struct MeshPushConstant
{
    VkDeviceAddress VertexAddress;    // 8 bytes
    VkDeviceAddress IndexAddress;     // 8 bytes
    VkDeviceAddress SkinAddress;      // 8 bytes — device address of bone offset buffer, 0 if not skinned
    uint32_t        MaterialID;       // 4 bytes
    uint32_t        TransformID;      // 4 bytes
    uint32_t        BoneCount;        // 4 bytes — 0 if not skinned
    uint32_t        _pad;             // 4 bytes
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
    MainRenderPass     MainPass;
    ShadowRenderPass   ShadowPass;
    DepthPreRenderPass DepthPrePass;


    std::vector<PipelineInfo> Pipelines;
    CachedMap<uint32_t, uint32_t, 16, UINT32_MAX> PipelineCache;

    // No longer used
    VkPipeline       MeshPipeline       = VK_NULL_HANDLE;
    VkPipelineLayout MeshPipelineLayout = VK_NULL_HANDLE;

    GeometryManager  Geometry;
    TextureManager   Textures;
    SkinManager      Skins;

    AllocatedBuffer  GeometryVertexBuffer;
    AllocatedBuffer  GeometryIndexBuffer;
    PoolAllocator    GeometryVertexAllocator { 512 * 1024 * 1024 };
    PoolAllocator    GeometryIndexAllocator  { 256 * 1024 * 1024 };

    std::vector<uint32_t> PipelineCommandStart;
    std::vector<uint32_t> PipelineCommandCount;


    std::atomic<bool> bNeedsResize { false };
    std::atomic<int>  TargetWidth  { 0 };
    std::atomic<int>  TargetHeight { 0 };

    ImmediateContext Immediate;
    DeletionQueue    Deletions;

    GpuTimer Timer;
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