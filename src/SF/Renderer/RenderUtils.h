#pragma once
#include <volk.h>
#include <vk_mem_alloc.h>
#include <functional>

#include "SF/Renderer/RendererTypes.h"
#include "SF/Contexts/DeviceContext.h"

namespace SF {

// ---------------------------------------------------------------------------
// RenderUtils
// ---------------------------------------------------------------------------
// Stateless utility functions that operate on raw Vulkan handles.
// No context structs required — any context can call these freely.
//
// Functions that return PendingUpload transfer ownership of the staging
// buffer to the caller. Call FreeUpload() after the GPU fence signals.
// ---------------------------------------------------------------------------

namespace Renderer {


// RenderUtils.h
void ImmediateSubmit(ImmediateContext& imm, DeviceContext& dev, std::function<void()>&& fn);
void InitImmediateContext(ImmediateContext& imm, DeviceContext& dev, VkQueue queue, uint32_t queueFamilyIndex);
void DestroyImmediateContext(ImmediateContext& imm, DeviceContext& dev);    
// ---------------------------------------------------------------------------
// Image layout transitions
// ---------------------------------------------------------------------------

void TransitionImageLayout(
    VkCommandBuffer cmd,
    VkImage         image,
    VkImageLayout   oldLayout,
    VkImageLayout   newLayout,
    bool            isTransferQueue = false);

// ---------------------------------------------------------------------------
// Buffer allocation
// ---------------------------------------------------------------------------

// Allocates an uninitialized buffer. Pass data=nullptr for mapped CPU buffers.
AllocatedBuffer AllocateBuffer(
    DeviceContext&     dev,
    size_t             size,
    VkBufferUsageFlags usage,
    VmaMemoryUsage     memoryUsage);

void DeallocateBuffer(DeviceContext& dev, AllocatedBuffer& buffer);

// ---------------------------------------------------------------------------
// Image allocation
// ---------------------------------------------------------------------------

// Allocates an uninitialized GPU-local image + image view.
AllocatedImage AllocateImage(
    DeviceContext&    dev,
    VkExtent3D        size,
    VkFormat          format,
    VkImageUsageFlags usage);

AllocatedImage AllocateDepthImage(
    DeviceContext&    dev,
    VkExtent3D        size,
    VkFormat          format);


void DeallocateImage(DeviceContext& dev, AllocatedImage& image);

// ---------------------------------------------------------------------------
// Uploads — return a PendingUpload the caller must free after fence signals
// ---------------------------------------------------------------------------

// Records a buffer copy into cmd. Caller owns the returned PendingUpload.
PendingUpload UploadBuffer(
    DeviceContext&     dev,
    VkCommandBuffer    cmd,
    AllocatedBuffer&   outBuffer,
    size_t             size,
    VkBufferUsageFlags usage,
    VmaMemoryUsage     memoryUsage,
    const void*        data);

// Uploads to an existing buffer
PendingUpload UploadToBuffer(
    DeviceContext&   dev,
    VkCommandBuffer  cmd,
    AllocatedBuffer& dstBuffer,
    size_t           dstOffset,
    size_t           size,
    const void*      data);


// Records an image copy + layout transitions into cmd. Caller owns the returned PendingUpload.
PendingUpload UploadImage(
    DeviceContext&   dev,
    VkCommandBuffer  cmd,
    AllocatedImage&  target,
    const void*      data,
    size_t           dataSize,
    bool             isTransferQueue = false);

// Frees the staging buffer after the GPU fence has signalled.
void FreeUpload(DeviceContext& dev, PendingUpload& upload);

// ---------------------------------------------------------------------------
// Descriptor sets
// ---------------------------------------------------------------------------

VkDescriptorSet CreateDescriptorSet(
    DeviceContext&        dev,
    VkDescriptorPool      pool,
    VkDescriptorSetLayout layout,
    VkImageView           imageView,
    VkSampler             sampler);

void FreeDescriptorSet(
    DeviceContext&   dev,
    VkDescriptorPool pool,
    VkDescriptorSet& set);

// ---------------------------------------------------------------------------
// Samplers
// ---------------------------------------------------------------------------

VkSampler CreateSampler(DeviceContext& dev, const VkSamplerCreateInfo& info);

} // namespace Renderer

} // namespace SF
