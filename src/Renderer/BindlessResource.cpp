#include "BindlessResource.h"
#include "RenderConstants.h"
#include "RenderContext.h"
#include "DeviceContext.h"
#include "RenderUtils.h"
#include "Log.h" 

// --- Bindless resources init ---

void CreateBindlessDescriptorPool_(BindlessResource& bindless, Renderer::DeviceContext& devCtx)
{
    const uint32_t frameCount = bindless.FRAME_COUNT;

    VkDescriptorPoolSize poolSizes[] = {
        { VK_DESCRIPTOR_TYPE_SAMPLER,        BindlessResource::MAX_SAMPLERS },
        { VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,  BindlessResource::MAX_TEXTURES },
        { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, frameCount + 1                           },  // frameData UBOs + address table
    };

    VkDescriptorPoolCreateInfo poolInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
    poolInfo.flags         = VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT;
    poolInfo.maxSets       = 1 + frameCount;  // 1 static set + frameCount per-frame sets
    poolInfo.poolSizeCount = static_cast<uint32_t>(std::size(poolSizes));
    poolInfo.pPoolSizes    = poolSizes;

    if (VK_OK(vkCreateDescriptorPool(devCtx.Device, &poolInfo, nullptr, &bindless.Pool)))
    {
        VkDescriptorPool p = bindless.Pool;
        VkDevice         d = devCtx.Device;
        bindless.Deletions.PushFunction([d, p]() { vkDestroyDescriptorPool(d, p, nullptr); });
    }
}

void CreateBindlessDescriptorSetLayouts_(BindlessResource& bindless, Renderer::DeviceContext& devCtx)
{
    // --- Static set layout (set 0) ---
    // Binding 0 - address table
    // Binding 1 - samplers
    // Binding 2 - textures
    VkDescriptorSetLayoutBinding staticBindings[3] = {};

    staticBindings[0].binding         = (uint32_t)BindlessResource::StaticBindingSlot::AddressTable;
    staticBindings[0].descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    staticBindings[0].descriptorCount = 1;
    staticBindings[0].stageFlags      = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;

    staticBindings[1].binding         = (uint32_t)BindlessResource::StaticBindingSlot::Samplers;
    staticBindings[1].descriptorType  = VK_DESCRIPTOR_TYPE_SAMPLER;
    staticBindings[1].descriptorCount = BindlessResource::MAX_SAMPLERS;
    staticBindings[1].stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT;

    staticBindings[2].binding         = (uint32_t)BindlessResource::StaticBindingSlot::Textures;
    staticBindings[2].descriptorType  = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
    staticBindings[2].descriptorCount = BindlessResource::MAX_TEXTURES;
    staticBindings[2].stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorBindingFlags staticBindingFlags[3] = {
        0,
        0,
        VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT,
    };

    VkDescriptorSetLayoutBindingFlagsCreateInfo staticFlagsInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO };
    staticFlagsInfo.bindingCount  = 3;
    staticFlagsInfo.pBindingFlags = staticBindingFlags;

    VkDescriptorSetLayoutCreateInfo staticLayoutInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
    staticLayoutInfo.pNext        = &staticFlagsInfo;
    staticLayoutInfo.flags        = VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT;
    staticLayoutInfo.bindingCount = 3;
    staticLayoutInfo.pBindings    = staticBindings;

    if (VK_OK(vkCreateDescriptorSetLayout(devCtx.Device, &staticLayoutInfo, nullptr, &bindless.Layout)))
    {
        VkDescriptorSetLayout l = bindless.Layout;
        VkDevice              d = devCtx.Device;
        bindless.Deletions.PushFunction([d, l]() { vkDestroyDescriptorSetLayout(d, l, nullptr); });
    }

    // --- Per-frame set layout (set 1) ---
    // Binding 0 - FrameData UBO
    VkDescriptorSetLayoutBinding frameDataBinding{};
    frameDataBinding.binding         = (uint32_t)BindlessResource::FrameBindingSlot::FrameData;
    frameDataBinding.descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    frameDataBinding.descriptorCount = 1;
    frameDataBinding.stageFlags      = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutCreateInfo frameDataLayoutInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
    frameDataLayoutInfo.bindingCount = 1;
    frameDataLayoutInfo.pBindings    = &frameDataBinding;

    if (VK_OK(vkCreateDescriptorSetLayout(devCtx.Device, &frameDataLayoutInfo, nullptr, &bindless.FrameDataLayout)))
    {
        VkDescriptorSetLayout l = bindless.FrameDataLayout;
        VkDevice              d = devCtx.Device;
        bindless.Deletions.PushFunction([d, l]() { vkDestroyDescriptorSetLayout(d, l, nullptr); });
    }
}

void AllocateBindlessDescriptorSets_(BindlessResource& bindless, Renderer::DeviceContext& devCtx)
{
    const uint32_t frameCount = bindless.FRAME_COUNT;

    // Allocate static set
    VkDescriptorSetAllocateInfo staticAllocInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
    staticAllocInfo.descriptorPool     = bindless.Pool;
    staticAllocInfo.descriptorSetCount = 1;
    staticAllocInfo.pSetLayouts        = &bindless.Layout;
    VK_CHECK(vkAllocateDescriptorSets(devCtx.Device, &staticAllocInfo, &bindless.Set));

    // Allocate per-frame sets
    bindless.FrameDataSets.resize(frameCount);
    std::vector<VkDescriptorSetLayout> frameLayouts(frameCount, bindless.FrameDataLayout);

    VkDescriptorSetAllocateInfo frameAllocInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
    frameAllocInfo.descriptorPool     = bindless.Pool;
    frameAllocInfo.descriptorSetCount = frameCount;
    frameAllocInfo.pSetLayouts        = frameLayouts.data();
    VK_CHECK(vkAllocateDescriptorSets(devCtx.Device, &frameAllocInfo, bindless.FrameDataSets.data()));
}

void CreateBindlessSamplers_(BindlessResource& bindless, Renderer::DeviceContext& devCtx)
{
    auto CreateSampler = [&](SamplerType type, VkFilter filter, VkSamplerAddressMode addressMode,
        bool anisotropy = false, bool compare = false)
    {
        VkSamplerCreateInfo samplerInfo{ VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };
        samplerInfo.magFilter        = filter;
        samplerInfo.minFilter        = filter;
        samplerInfo.mipmapMode       = VK_SAMPLER_MIPMAP_MODE_LINEAR;
        samplerInfo.addressModeU     = addressMode;
        samplerInfo.addressModeV     = addressMode;
        samplerInfo.addressModeW     = addressMode;
        samplerInfo.anisotropyEnable = anisotropy ? VK_TRUE : VK_FALSE;
        samplerInfo.maxAnisotropy    = anisotropy ? 16.0f : 1.0f;
        samplerInfo.compareEnable    = compare ? VK_TRUE : VK_FALSE;
        samplerInfo.compareOp        = compare ? VK_COMPARE_OP_LESS_OR_EQUAL : VK_COMPARE_OP_NEVER;
        samplerInfo.borderColor      = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;
        samplerInfo.maxLod           = VK_LOD_CLAMP_NONE;

        VK_CHECK(vkCreateSampler(devCtx.Device, &samplerInfo, nullptr,
            &bindless.Samplers[(uint32_t)type]));
    };

    CreateSampler(SamplerType::LinearRepeat,  VK_FILTER_LINEAR,  VK_SAMPLER_ADDRESS_MODE_REPEAT);
    CreateSampler(SamplerType::LinearClamp,   VK_FILTER_LINEAR,  VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE);
    CreateSampler(SamplerType::NearestRepeat, VK_FILTER_NEAREST, VK_SAMPLER_ADDRESS_MODE_REPEAT);
    CreateSampler(SamplerType::NearestClamp,  VK_FILTER_NEAREST, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE);
    CreateSampler(SamplerType::Anisotropic,   VK_FILTER_LINEAR,  VK_SAMPLER_ADDRESS_MODE_REPEAT,          true);
    CreateSampler(SamplerType::ShadowCompare, VK_FILTER_LINEAR,  VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER, false, true);
    CreateSampler(SamplerType::LinearBorder,  VK_FILTER_LINEAR,  VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER);
    bindless.SamplerCount = (uint32_t)SamplerType::Count;

    bindless.Deletions.PushFunction([&bindless, &devCtx]() {
        for (uint32_t i = 0; i < bindless.SamplerCount; i++)
            if (bindless.Samplers[i] != VK_NULL_HANDLE)
                vkDestroySampler(devCtx.Device, bindless.Samplers[i], nullptr);
    });
}

void AllocateBindlessBuffers_(BindlessResource& bindless, Renderer::DeviceContext& devCtx)
{   
    LOG("AllocateBindlessBuffers_ start");
    using BR = BindlessResource;   
    auto AllocateBuffer = [&](Renderer::AllocatedBuffer& buffer, VkDeviceSize size, VkBufferUsageFlags usage)
    {
        VmaAllocationCreateInfo vmaAllocInfo{};
        vmaAllocInfo.usage = VMA_MEMORY_USAGE_CPU_TO_GPU;
        vmaAllocInfo.flags = VMA_ALLOCATION_CREATE_MAPPED_BIT;

        VkBufferCreateInfo bufferInfo{ VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
        bufferInfo.size  = size;
        bufferInfo.usage = usage;


        //LOG("Allocating");
        VmaAllocationInfo vmaInfo{};
        auto result = vmaCreateBuffer(devCtx.Allocator, &bufferInfo, &vmaAllocInfo,
            &buffer.Buffer, &buffer.Allocation, &vmaInfo);
        buffer.pMappedData = vmaInfo.pMappedData;
        buffer.Size        = size;    
        //LOG("Allocating Done");

        if (result != VK_SUCCESS)
        {
            LOG("vmaCreateBuffer FAILED: {} bytes, result={}", size, (int)result);
            return;
        }
        bindless.Deletions.PushFunction([&buffer, &devCtx]() {
            vmaDestroyBuffer(devCtx.Allocator, buffer.Buffer, buffer.Allocation);
        });
    };


    const uint32_t frameCount = bindless.FRAME_COUNT;
    const uint32_t perFrameCount = (uint32_t)BR::PerFrameAddressSlot::Count;
    const uint32_t staticCount   = (uint32_t)BR::StaticAddressSlot::Count;
    const VkDeviceSize addressTableSize = sizeof(BR::PaddedAddress) * (frameCount * perFrameCount + staticCount);  

    AllocateBuffer(bindless.AddressBuffer, addressTableSize, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT);


    bindless.TransformBuffers.resize(frameCount);
    bindless.MaterialBuffers.resize(frameCount);
    bindless.FrameDataBuffers.resize(frameCount); 

    bindless.RenderableObjectBuffers.resize(frameCount);
    bindless.IndirectDrawBuffers.resize(frameCount);      

    bindless.MainInstanceIDListBuffers.resize(frameCount);
    bindless.PrePassInstanceIDListBuffers.resize(frameCount); 

    bindless.SelectionInstanceIDListBuffers.resize(frameCount);

    bindless.ShadowInstanceIDListBuffers.resize(frameCount);
    bindless.TransparentInstanceIDListBuffers.resize(frameCount);  



    constexpr VkBufferUsageFlags kSSBOFlags =
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
        VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;  

    constexpr VkBufferUsageFlags kIndirectFlags =
        VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT |
        VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;

    constexpr VkBufferUsageFlags kInstanceIDListFlags =
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
        VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;

    Maths::Mat4 identity = Maths::Mat4(1.0f);

    for (uint32_t i = 0; i < frameCount; i++)
    {
        AllocateBuffer(bindless.TransformBuffers[i],
            sizeof(Maths::Mat4) * BR::MAX_TRANSFORMS, kSSBOFlags);

        AllocateBuffer(bindless.MaterialBuffers[i],
            BR::MAX_MATERIAL_BUFFER_MB * 1024 * 1024,
            kSSBOFlags);

        AllocateBuffer(bindless.FrameDataBuffers[i],
            sizeof(Renderer::FrameData),
            VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT);

        memcpy((Maths::Mat4*)bindless.TransformBuffers[i].pMappedData, &identity, sizeof(Maths::Mat4)); 

        AllocateBuffer(bindless.RenderableObjectBuffers[i],
            sizeof(Renderer::RenderableObject) * BR::MAX_SCENE_OBJECTS, kSSBOFlags);

        AllocateBuffer(bindless.IndirectDrawBuffers[i],
            sizeof(VkDrawIndexedIndirectCommand) * BR::MAX_DRAW_COMMANDS, kIndirectFlags); 

        // Ids for different render passes     
        AllocateBuffer(bindless.MainInstanceIDListBuffers[i],
            sizeof(uint32_t) * BR::MAX_SCENE_OBJECTS, kInstanceIDListFlags); 

        AllocateBuffer(bindless.PrePassInstanceIDListBuffers[i],
            sizeof(uint32_t) * BR::MAX_SCENE_OBJECTS, kInstanceIDListFlags); 

        AllocateBuffer(bindless.SelectionInstanceIDListBuffers[i],
            sizeof(uint32_t) * BR::MAX_SCENE_OBJECTS, kInstanceIDListFlags);

        AllocateBuffer(bindless.ShadowInstanceIDListBuffers[i],
            sizeof(uint32_t) * BR::MAX_SCENE_OBJECTS, kInstanceIDListFlags);

        AllocateBuffer(bindless.TransparentInstanceIDListBuffers[i],
            sizeof(uint32_t) * BR::MAX_SCENE_OBJECTS, kInstanceIDListFlags);
    }                      

    LOG("AllocateBindlessBuffers_ end");
}

void BuildBindlessAddressTable_(BindlessResource& bindless, Renderer::DeviceContext& devCtx)
{  
    LOG("BuildBindlessAddressTable_ start");
    using BR = BindlessResource;
    const uint32_t frameCount    = bindless.FRAME_COUNT;
    BR::PaddedAddress* addressTable = (BR::PaddedAddress*)bindless.AddressBuffer.pMappedData;
    auto PerFrame = [&](BR::PerFrameAddressSlot slot) -> BR::PaddedAddress* {
        return addressTable + (uint32_t)slot * frameCount;
    };
    auto Static = [&](BR::StaticAddressSlot slot) -> BR::PaddedAddress* {
        return addressTable + (uint32_t)BR::PerFrameAddressSlot::Count * frameCount + (uint32_t)slot;
    };
    VkBufferDeviceAddressInfo addrInfo{ VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO };   
    for (uint32_t i = 0; i < frameCount; i++)
    {
        addrInfo.buffer = bindless.TransformBuffers[i].Buffer;
        PerFrame(BR::PerFrameAddressSlot::Transforms)[i].address = vkGetBufferDeviceAddress(devCtx.Device, &addrInfo);
        LOG("Frame {}: Transforms:        0x{:x}", i, PerFrame(BR::PerFrameAddressSlot::Transforms)[i].address);

        addrInfo.buffer = bindless.MaterialBuffers[i].Buffer;
        PerFrame(BR::PerFrameAddressSlot::Materials)[i].address = vkGetBufferDeviceAddress(devCtx.Device, &addrInfo);
        LOG("Frame {}: Materials:         0x{:x}", i, PerFrame(BR::PerFrameAddressSlot::Materials)[i].address);

        addrInfo.buffer = bindless.RenderableObjectBuffers[i].Buffer;
        PerFrame(BR::PerFrameAddressSlot::RenderableObjects)[i].address = vkGetBufferDeviceAddress(devCtx.Device, &addrInfo);
        LOG("Frame {}: RenderableObjects: 0x{:x}", i, PerFrame(BR::PerFrameAddressSlot::RenderableObjects)[i].address);

        addrInfo.buffer = bindless.MainInstanceIDListBuffers[i].Buffer;
        PerFrame(BR::PerFrameAddressSlot::MainInstanceIDs)[i].address = vkGetBufferDeviceAddress(devCtx.Device, &addrInfo);
        LOG("Frame {}: MainInstanceIDs:   0x{:x}", i, PerFrame(BR::PerFrameAddressSlot::MainInstanceIDs)[i].address);

        addrInfo.buffer = bindless.PrePassInstanceIDListBuffers[i].Buffer;
        PerFrame(BR::PerFrameAddressSlot::PrePassInstanceIDs)[i].address = vkGetBufferDeviceAddress(devCtx.Device, &addrInfo);
        LOG("Frame {}: PrePassInstanceIDs:0x{:x}", i, PerFrame(BR::PerFrameAddressSlot::PrePassInstanceIDs)[i].address);

        addrInfo.buffer = bindless.SelectionInstanceIDListBuffers[i].Buffer;
        PerFrame(BR::PerFrameAddressSlot::SelectionInstanceIDs)[i].address = vkGetBufferDeviceAddress(devCtx.Device, &addrInfo);
        LOG("Frame {}: SelectionInstanceIDs:0x{:x}", i, PerFrame(BR::PerFrameAddressSlot::SelectionInstanceIDs)[i].address);

        addrInfo.buffer = bindless.ShadowInstanceIDListBuffers[i].Buffer;
        PerFrame(BR::PerFrameAddressSlot::ShadowInstanceIDs)[i].address = vkGetBufferDeviceAddress(devCtx.Device, &addrInfo);
        LOG("Frame {}: ShadowInstanceIDs: 0x{:x}", i, PerFrame(BR::PerFrameAddressSlot::ShadowInstanceIDs)[i].address);

        addrInfo.buffer = bindless.TransparentInstanceIDListBuffers[i].Buffer;
        PerFrame(BR::PerFrameAddressSlot::TransparentInstanceIDs)[i].address = vkGetBufferDeviceAddress(devCtx.Device, &addrInfo);
        LOG("Frame {}: TransparentIDs:    0x{:x}", i, PerFrame(BR::PerFrameAddressSlot::TransparentInstanceIDs)[i].address);
    }

    addrInfo.buffer = bindless.GeometryVertexBuffer.Buffer;
    Static(BR::StaticAddressSlot::VertexBuffer)->address = vkGetBufferDeviceAddress(devCtx.Device, &addrInfo);
    LOG("VertexBuffer address:  0x{:x}", Static(BR::StaticAddressSlot::VertexBuffer)->address);

    addrInfo.buffer = bindless.GeometryIndexBuffer.Buffer;
    Static(BR::StaticAddressSlot::IndexBuffer)->address = vkGetBufferDeviceAddress(devCtx.Device, &addrInfo);
    LOG("IndexBuffer address:   0x{:x}", Static(BR::StaticAddressSlot::IndexBuffer)->address);
    
    LOG("BuildBindlessAddressTable_ end");
}


void WriteBindlessDescriptorSets_(BindlessResource& bindless, Renderer::DeviceContext& devCtx)
{
    const uint32_t frameCount = bindless.FRAME_COUNT;

    // --- Write static set ---
    VkDescriptorBufferInfo addrBufInfo{};
    addrBufInfo.buffer = bindless.AddressBuffer.Buffer;
    addrBufInfo.offset = 0;
    addrBufInfo.range  = VK_WHOLE_SIZE;

    VkDescriptorImageInfo samplerInfos[BindlessResource::MAX_SAMPLERS] = {};
    for (uint32_t i = 0; i < bindless.SamplerCount; i++)
        samplerInfos[i].sampler = bindless.Samplers[i];

    VkWriteDescriptorSet staticWrites[2] = {};

    staticWrites[0].sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    staticWrites[0].dstSet          = bindless.Set;
    staticWrites[0].dstBinding      = (uint32_t)BindlessResource::StaticBindingSlot::AddressTable;
    staticWrites[0].descriptorCount = 1;
    staticWrites[0].descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    staticWrites[0].pBufferInfo     = &addrBufInfo;

    staticWrites[1].sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    staticWrites[1].dstSet          = bindless.Set;
    staticWrites[1].dstBinding      = (uint32_t)BindlessResource::StaticBindingSlot::Samplers;
    staticWrites[1].descriptorCount = bindless.SamplerCount;
    staticWrites[1].descriptorType  = VK_DESCRIPTOR_TYPE_SAMPLER;
    staticWrites[1].pImageInfo      = samplerInfos;

    vkUpdateDescriptorSets(devCtx.Device, 2, staticWrites, 0, nullptr);

    // --- Write per-frame sets ---
    for (uint32_t i = 0; i < frameCount; i++)
    {
        VkDescriptorBufferInfo frameDataInfo{};
        frameDataInfo.buffer = bindless.FrameDataBuffers[i].Buffer;
        frameDataInfo.offset = 0;
        frameDataInfo.range  = VK_WHOLE_SIZE;

        VkWriteDescriptorSet frameWrite{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
        frameWrite.dstSet          = bindless.FrameDataSets[i];
        frameWrite.dstBinding      = (uint32_t)BindlessResource::FrameBindingSlot::FrameData;
        frameWrite.descriptorCount = 1;
        frameWrite.descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        frameWrite.pBufferInfo     = &frameDataInfo;

        vkUpdateDescriptorSets(devCtx.Device, 1, &frameWrite, 0, nullptr);
    }
}

void CreateBindlessPipelineLayout_(BindlessResource& bindless, Renderer::DeviceContext& devCtx)
{
    VkDescriptorSetLayout setLayouts[] = {
        bindless.Layout,
        bindless.FrameDataLayout
    };

    VkPipelineLayoutCreateInfo layoutInfo{ VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
    layoutInfo.setLayoutCount         = 2;
    layoutInfo.pSetLayouts            = setLayouts;
    layoutInfo.pushConstantRangeCount = 0;
    layoutInfo.pPushConstantRanges    = nullptr;

    if (VK_OK(vkCreatePipelineLayout(devCtx.Device, &layoutInfo, nullptr, &bindless.PipelineLayout))) {
        VkPipelineLayout l = bindless.PipelineLayout;
        VkDevice         d = devCtx.Device;
        bindless.Deletions.PushFunction([d, l]() { vkDestroyPipelineLayout(d, l, nullptr); });
    }
}



void AllocateBindlessGeometryBuffers_(BindlessResource& bindless, Renderer::DeviceContext& devCtx)
{
    auto AllocateGPUBuffer = [&](Renderer::AllocatedBuffer& buffer, VkDeviceSize size, VkBufferUsageFlags usage)
    {
        VmaAllocationCreateInfo vmaAllocInfo{};
        vmaAllocInfo.usage = VMA_MEMORY_USAGE_GPU_ONLY;

        VkBufferCreateInfo bufferInfo{ VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
        bufferInfo.size  = size;
        bufferInfo.usage = usage;

        vmaCreateBuffer(devCtx.Allocator, &bufferInfo, &vmaAllocInfo,
            &buffer.Buffer, &buffer.Allocation, nullptr);
        buffer.Size = size;

        bindless.Deletions.PushFunction([&buffer, &devCtx]() {
            vmaDestroyBuffer(devCtx.Allocator, buffer.Buffer, buffer.Allocation);
        });
    };

    constexpr VkBufferUsageFlags kVertexFlags =
        VK_BUFFER_USAGE_VERTEX_BUFFER_BIT   |
        VK_BUFFER_USAGE_TRANSFER_DST_BIT    |
        VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    
    constexpr VkBufferUsageFlags kIndexFlags =
        VK_BUFFER_USAGE_INDEX_BUFFER_BIT    |
        VK_BUFFER_USAGE_TRANSFER_DST_BIT    |
        VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    
    AllocateGPUBuffer(bindless.GeometryVertexBuffer, bindless.GeometryVertexAllocator.Capacity(), kVertexFlags);
    AllocateGPUBuffer(bindless.GeometryIndexBuffer,  bindless.GeometryIndexAllocator.Capacity(),  kIndexFlags);  


    LOG("BINDLESS GEO BUFFER: {}", (void*)bindless.GeometryVertexBuffer.Buffer);
    LOG("BINDLESS INDEX BUFFER: {}", (void*)bindless.GeometryIndexBuffer.Buffer);
}


void CreateBindlessResources_(BindlessResource& bindless, Renderer::DeviceContext& devCtx)
{   
    AllocateBindlessGeometryBuffers_    (bindless, devCtx);
    CreateBindlessDescriptorPool_       (bindless, devCtx);
    CreateBindlessDescriptorSetLayouts_ (bindless, devCtx);
    AllocateBindlessDescriptorSets_     (bindless, devCtx);
    CreateBindlessSamplers_             (bindless, devCtx);
    AllocateBindlessBuffers_            (bindless, devCtx);
    BuildBindlessAddressTable_          (bindless, devCtx);
    WriteBindlessDescriptorSets_        (bindless, devCtx); 
    CreateBindlessPipelineLayout_       (bindless, devCtx); 
} 




namespace Renderer {namespace Bindless {
void Init(BindlessResource& bindless, Renderer::RenderContext& renderCtx, Renderer::DeviceContext &devCtx) {
   bindless.FRAME_COUNT = renderCtx.FrameContextCount;

   CreateBindlessResources_(bindless, devCtx);

    
} 


void Destroy(BindlessResource& bindless, Renderer::RenderContext& renderCtx, Renderer::DeviceContext &devCtx) {
   bindless.Deletions.Flush();  
}
}}


