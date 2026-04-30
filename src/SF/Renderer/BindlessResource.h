#pragma once
#include "SF/Renderer/RendererTypes.h" 
#include "SF/Core/PoolAllocator.h"
#include <vector>

namespace SF {

namespace Renderer {
    struct RenderContext;
    struct DeviceContext;
}

struct BindlessResource
{   
    
    uint32_t FRAME_COUNT = 3;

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
        SelectionInstanceIDs,       
        ShadowInstanceIDs,     
        TransparentInstanceIDs,
        Count                 
    };
    
    enum class StaticAddressSlot : uint32_t
    {
        VertexBuffer, 
        IndexBuffer,  
        SkinBuffer,   
        Count        
    };




    VkPipelineLayout PipelineLayout = VK_NULL_HANDLE;  // shared layout for all bindless pipelines

    
    // Samplers — never change
    VkSampler Samplers[MAX_SAMPLERS] = {};
    uint32_t  SamplerCount          = 0;


    // geometry buffer
    Renderer::AllocatedBuffer  GeometryVertexBuffer;
    Renderer::AllocatedBuffer  GeometryIndexBuffer;
    PoolAllocator              GeometryVertexAllocator { 512 * 1024 * 1024 };
    PoolAllocator              GeometryIndexAllocator  { 256 * 1024 * 1024 };

    Renderer::AllocatedBuffer  SkinBuffer;
    PoolAllocator              SkinAllocator { 1'000'000 };  // total allowed joints (uint32_t)


    // Static descriptor set — address table + samplers + textures
    VkDescriptorPool      Pool        = VK_NULL_HANDLE;
    VkDescriptorSetLayout Layout      = VK_NULL_HANDLE;
    VkDescriptorSet       Set         = VK_NULL_HANDLE;

    // Per frame context descriptor set — FrameData UBO
    VkDescriptorSetLayout FrameDataLayout = VK_NULL_HANDLE;
    std::vector<VkDescriptorSet> FrameDataSets;

    // Per frame context buffers
    std::vector<Renderer::AllocatedBuffer> TransformBuffers;
    std::vector<Renderer::AllocatedBuffer> MaterialBuffers;
    std::vector<Renderer::AllocatedBuffer> FrameDataBuffers;


    std::vector<Renderer::AllocatedBuffer> RenderableObjectBuffers;
    std::vector<Renderer::AllocatedBuffer> IndirectDrawBuffers;    // shared across all passes, partitioned by offset          


    std::vector<Renderer::AllocatedBuffer> MainInstanceIDListBuffers; 
      
    std::vector<Renderer::AllocatedBuffer> PrePassInstanceIDListBuffers;  

    std::vector<Renderer::AllocatedBuffer> SelectionInstanceIDListBuffers;     

    std::vector<Renderer::AllocatedBuffer> ShadowInstanceIDListBuffers; 
    std::vector<Renderer::AllocatedBuffer> TransparentInstanceIDListBuffers; 

    // Address table — single buffer, written once at init
    Renderer::AllocatedBuffer AddressBuffer;


    Renderer::DeletionQueue   Deletions; 
}; 

namespace Renderer {namespace Bindless {
void Init(BindlessResource& bindless, Renderer::RenderContext& renderCtx, Renderer::DeviceContext &devCtx); 
void Destroy(BindlessResource& bindless, Renderer::RenderContext& renderCtx, Renderer::DeviceContext &devCtx);
}}


} // namespace SF
