#include "SF/Renderer/RenderUtils.h"
#include "SF/Core/Log.h"
#include <cstring>

namespace SF {





void Renderer::ImmediateSubmit(ImmediateContext& imm, DeviceContext& dev, std::function<void()>&& fn)
{
    vkResetCommandBuffer(imm.CommandBuffer, 0);

    VkCommandBufferBeginInfo beginInfo{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(imm.CommandBuffer, &beginInfo);

    fn();

    vkEndCommandBuffer(imm.CommandBuffer);

    VkSubmitInfo submitInfo{ VK_STRUCTURE_TYPE_SUBMIT_INFO };
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers    = &imm.CommandBuffer;

    vkQueueSubmit(imm.Queue, 1, &submitInfo, imm.Fence);
    vkWaitForFences(dev.Device, 1, &imm.Fence, VK_TRUE, UINT64_MAX);
    vkResetFences(dev.Device, 1, &imm.Fence);
}  

void Renderer::InitImmediateContext(ImmediateContext& imm, DeviceContext& dev, VkQueue queue, uint32_t queueFamilyIndex)
{
    imm.Queue = queue;

    VkCommandPoolCreateInfo poolInfo{ VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
    poolInfo.flags            = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    poolInfo.queueFamilyIndex = queueFamilyIndex;
    VK_CHECK(vkCreateCommandPool(dev.Device, &poolInfo, nullptr, &imm.CommandPool));

    VkCommandBufferAllocateInfo allocInfo{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
    allocInfo.commandPool        = imm.CommandPool;
    allocInfo.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandBufferCount = 1;
    VK_CHECK(vkAllocateCommandBuffers(dev.Device, &allocInfo, &imm.CommandBuffer));

    VkFenceCreateInfo fenceInfo{ VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
    VK_CHECK(vkCreateFence(dev.Device, &fenceInfo, nullptr, &imm.Fence));


}

void Renderer::DestroyImmediateContext(ImmediateContext& imm, DeviceContext& dev)
{
    if (imm.CommandPool != VK_NULL_HANDLE) {
        vkDestroyCommandPool(dev.Device, imm.CommandPool, nullptr);
        imm.CommandPool = VK_NULL_HANDLE;
    }
    if (imm.Fence != VK_NULL_HANDLE) {
        vkDestroyFence(dev.Device, imm.Fence, nullptr);
        imm.Fence = VK_NULL_HANDLE;
    }
}


// ---------------------------------------------------------------------------
// Image layout transitions
// ---------------------------------------------------------------------------

void Renderer::TransitionImageLayout(
    VkCommandBuffer cmd,
    VkImage         image,
    VkImageLayout   oldLayout,
    VkImageLayout   newLayout,
    bool            isTransferQueue)
{
    VkImageMemoryBarrier barrier{ VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER };
    barrier.oldLayout           = oldLayout;
    barrier.newLayout           = newLayout;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image               = image;

    // Detect depth layouts and set aspect mask accordingly
    bool isDepth = (newLayout == VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL         ||
                    newLayout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL  ||
                    newLayout == VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL           ||
                    oldLayout == VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL          ||
                    oldLayout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL  ||
                    oldLayout == VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL);

    barrier.subresourceRange.aspectMask     = isDepth ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.baseMipLevel   = 0;
    barrier.subresourceRange.levelCount     = 1;
    barrier.subresourceRange.baseArrayLayer = 0;
    barrier.subresourceRange.layerCount     = 1;
    

    VkPipelineStageFlags srcStage, dstStage;
    switch (oldLayout) {
        case VK_IMAGE_LAYOUT_UNDEFINED:
            barrier.srcAccessMask = 0;
            srcStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
            break;
        case VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL:
            barrier.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
            srcStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
            break;
        case VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL:
            barrier.srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
            srcStage = VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
            break;
        case VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL:
            barrier.srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
            srcStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
            break;
        case VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL:
            barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
            srcStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
            break;
        case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL:
            barrier.srcAccessMask = VK_ACCESS_SHADER_READ_BIT;
            srcStage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
            break;
        default:
            barrier.srcAccessMask = 0;
            srcStage = VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT;
            break;
    }
    switch (newLayout) {
        case VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL:
            barrier.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
            dstStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
            break;
        case VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL:
            barrier.dstAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
            dstStage = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
            break;
        case VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL:
            barrier.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
            dstStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
            break;
        case VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL:
            barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
            dstStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
            break;
        case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL:
            barrier.dstAccessMask = isTransferQueue ? 0 : VK_ACCESS_SHADER_READ_BIT;
            dstStage = isTransferQueue ? VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT : VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
            break;
        case VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL:
            barrier.dstAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
            dstStage = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
            break;
        case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR:
            barrier.dstAccessMask = 0;
            dstStage = VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT;
            break;
        default:
            barrier.dstAccessMask = 0;
            dstStage = VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT;
            break;
    }
    vkCmdPipelineBarrier(cmd, srcStage, dstStage, 0, 0, nullptr, 0, nullptr, 1, &barrier);
}

// ---------------------------------------------------------------------------
// Buffer allocation
// ---------------------------------------------------------------------------

Renderer::AllocatedBuffer Renderer::AllocateBuffer(
    DeviceContext&     dev,
    size_t             size,
    VkBufferUsageFlags usage,
    VmaMemoryUsage     memoryUsage)
{
    AllocatedBuffer buffer;
    buffer.Size = size;

    VkBufferCreateInfo bufferInfo{ VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
    bufferInfo.size  = size;
    bufferInfo.usage = usage;

    VmaAllocationCreateInfo allocInfo{};
    allocInfo.usage         = memoryUsage;
    allocInfo.flags         = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
                              VMA_ALLOCATION_CREATE_MAPPED_BIT;
    allocInfo.requiredFlags = VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

    VmaAllocationInfo result{};
    vmaCreateBuffer(dev.Allocator, &bufferInfo, &allocInfo,
        &buffer.Buffer, &buffer.Allocation, &result);

    buffer.pMappedData = result.pMappedData;

    return buffer;
}

void Renderer::DeallocateBuffer(DeviceContext& dev, AllocatedBuffer& buffer) {
    if (buffer.Buffer != VK_NULL_HANDLE && buffer.Allocation != nullptr) {
        vmaDestroyBuffer(dev.Allocator, buffer.Buffer, buffer.Allocation);
        buffer.Buffer     = VK_NULL_HANDLE;
        buffer.Allocation = nullptr;
        buffer.Size       = 0;
    }
}

// ---------------------------------------------------------------------------
// Image allocation
// ---------------------------------------------------------------------------

Renderer::AllocatedImage Renderer::AllocateImage(
    DeviceContext&    dev,
    VkExtent3D        size,
    VkFormat          format,
    VkImageUsageFlags usage)
{
    AllocatedImage image;
    image.Extent = size;
    image.Format = format;

    VkImageCreateInfo imageInfo{ VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
    imageInfo.imageType   = VK_IMAGE_TYPE_2D;
    imageInfo.format      = format;
    imageInfo.extent      = size;
    imageInfo.mipLevels   = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.samples     = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.tiling      = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.usage       = usage;

    VmaAllocationCreateInfo allocInfo{};
    allocInfo.usage         = VMA_MEMORY_USAGE_GPU_ONLY;
    allocInfo.requiredFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;

    vmaCreateImage(dev.Allocator, &imageInfo, &allocInfo,
        &image.Image, &image.Allocation, nullptr);

    VkImageViewCreateInfo viewInfo{ VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO };
    viewInfo.viewType                        = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.image                           = image.Image;
    viewInfo.format                          = format;
    viewInfo.subresourceRange.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT;
    viewInfo.subresourceRange.baseMipLevel   = 0;
    viewInfo.subresourceRange.levelCount     = 1;
    viewInfo.subresourceRange.baseArrayLayer = 0;
    viewInfo.subresourceRange.layerCount     = 1;

    VK_CHECK(vkCreateImageView(dev.Device, &viewInfo, nullptr, &image.ImageView));

    return image;
}

Renderer::AllocatedImage Renderer::AllocateDepthImage(
    DeviceContext&    dev,
    VkExtent3D        size,
    VkFormat          format)
{
    AllocatedImage image;
    image.Extent = size;
    image.Format = format;

    VkImageCreateInfo imageInfo{ VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
    imageInfo.imageType   = VK_IMAGE_TYPE_2D;
    imageInfo.format      = format;
    imageInfo.extent      = size;
    imageInfo.mipLevels   = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.samples     = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.tiling      = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.usage       = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;

    VmaAllocationCreateInfo allocInfo{};
    allocInfo.usage         = VMA_MEMORY_USAGE_GPU_ONLY;
    allocInfo.requiredFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
    vmaCreateImage(dev.Allocator, &imageInfo, &allocInfo,
        &image.Image, &image.Allocation, nullptr);

    VkImageViewCreateInfo viewInfo{ VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO };
    viewInfo.viewType                        = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.image                           = image.Image;
    viewInfo.format                          = format;
    viewInfo.subresourceRange.aspectMask     = VK_IMAGE_ASPECT_DEPTH_BIT;
    viewInfo.subresourceRange.baseMipLevel   = 0;
    viewInfo.subresourceRange.levelCount     = 1;
    viewInfo.subresourceRange.baseArrayLayer = 0;
    viewInfo.subresourceRange.layerCount     = 1;
    VK_CHECK(vkCreateImageView(dev.Device, &viewInfo, nullptr, &image.ImageView)); 

    return image;
} 

   
void Renderer::DeallocateImage(DeviceContext& dev, AllocatedImage& image) {
    if (image.ImageView != VK_NULL_HANDLE) {
        vkDestroyImageView(dev.Device, image.ImageView, nullptr);
        image.ImageView = VK_NULL_HANDLE;
    }
    if (image.Image != VK_NULL_HANDLE && image.Allocation != nullptr) {
        vmaDestroyImage(dev.Allocator, image.Image, image.Allocation);
        image.Image      = VK_NULL_HANDLE;
        image.Allocation = nullptr;
    }
    image.Extent = { 0, 0, 0 };
    image.Format = VK_FORMAT_UNDEFINED;
}

// ---------------------------------------------------------------------------
// Uploads
// ---------------------------------------------------------------------------

Renderer::PendingUpload Renderer::UploadBuffer(
    DeviceContext&     dev,
    VkCommandBuffer    cmd,
    AllocatedBuffer&   outBuffer,
    size_t             size,
    VkBufferUsageFlags usage,
    VmaMemoryUsage     memoryUsage,
    const void*        data)
{
    outBuffer.Size = size;

    // Staging source — CPU writable, mapped
    PendingUpload pending{};

    VkBufferCreateInfo stagingInfo{ VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
    stagingInfo.size  = size;
    stagingInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;

    VmaAllocationCreateInfo stagingAllocInfo{};
    stagingAllocInfo.usage = VMA_MEMORY_USAGE_AUTO;
    stagingAllocInfo.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
                             VMA_ALLOCATION_CREATE_MAPPED_BIT;

    VmaAllocationInfo stagingResult{};
    vmaCreateBuffer(dev.Allocator, &stagingInfo, &stagingAllocInfo,
        &pending.Buffer, &pending.Allocation, &stagingResult);

    memcpy(stagingResult.pMappedData, data, size);

    // Device-local destination
    VkBufferCreateInfo deviceInfo{ VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
    deviceInfo.size  = size;
    deviceInfo.usage = usage | VK_BUFFER_USAGE_TRANSFER_DST_BIT;

    VmaAllocationCreateInfo deviceAllocInfo{};
    deviceAllocInfo.usage = memoryUsage;
    vmaCreateBuffer(dev.Allocator, &deviceInfo, &deviceAllocInfo,
        &outBuffer.Buffer, &outBuffer.Allocation, nullptr);

    // Record copy — caller is responsible for the command buffer being open
    VkBufferCopy copyRegion{};
    copyRegion.size = size;
    vkCmdCopyBuffer(cmd, pending.Buffer, outBuffer.Buffer, 1, &copyRegion);

    // Return staging buffer — caller keeps it alive until fence signals
    return pending;
}

Renderer::PendingUpload Renderer::UploadToBuffer(
    DeviceContext&   dev,
    VkCommandBuffer  cmd,
    AllocatedBuffer& dstBuffer,
    size_t           dstOffset,
    size_t           size,
    const void*      data)
{
    PendingUpload pending{};

    // Staging buffer
    VkBufferCreateInfo stagingInfo{ VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
    stagingInfo.size  = size;
    stagingInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;

    VmaAllocationCreateInfo stagingAllocInfo{};
    stagingAllocInfo.usage = VMA_MEMORY_USAGE_AUTO;
    stagingAllocInfo.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
                             VMA_ALLOCATION_CREATE_MAPPED_BIT;

    VmaAllocationInfo stagingResult{};
    vmaCreateBuffer(dev.Allocator, &stagingInfo, &stagingAllocInfo,
        &pending.Buffer, &pending.Allocation, &stagingResult);

    memcpy(stagingResult.pMappedData, data, size);

    // Copy to dst at offset
    VkBufferCopy copyRegion{};
    copyRegion.srcOffset = 0;
    copyRegion.dstOffset = dstOffset;
    copyRegion.size      = size;
    vkCmdCopyBuffer(cmd, pending.Buffer, dstBuffer.Buffer, 1, &copyRegion);

    return pending;
}

Renderer::PendingUpload Renderer::UploadImage(
    DeviceContext&  dev,
    VkCommandBuffer cmd,
    AllocatedImage& target,
    const void*     data,
    size_t          dataSize,
    bool            isTransferQueue)
{
    PendingUpload pending{};

    VkBufferCreateInfo bufferInfo{ VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
    bufferInfo.size  = dataSize;
    bufferInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;

    VmaAllocationCreateInfo allocInfo{};
    allocInfo.usage = VMA_MEMORY_USAGE_AUTO;
    allocInfo.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
                      VMA_ALLOCATION_CREATE_MAPPED_BIT;

    VmaAllocationInfo stagingResult{};
    vmaCreateBuffer(dev.Allocator, &bufferInfo, &allocInfo,
        &pending.Buffer, &pending.Allocation, &stagingResult);

    memcpy(stagingResult.pMappedData, data, dataSize);

    TransitionImageLayout(cmd, target.Image,
        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, isTransferQueue);

    VkBufferImageCopy copy{};
    copy.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
    copy.imageExtent      = target.Extent;
    vkCmdCopyBufferToImage(cmd, pending.Buffer, target.Image,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copy);

    TransitionImageLayout(cmd, target.Image,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, isTransferQueue);

    // Return staging buffer — caller keeps it alive until fence signals
    return pending;
}

void Renderer::FreeUpload(DeviceContext& dev, PendingUpload& upload) {
    if (upload.Buffer != VK_NULL_HANDLE && upload.Allocation != nullptr) {
        vmaDestroyBuffer(dev.Allocator, upload.Buffer, upload.Allocation);
        upload.Buffer     = VK_NULL_HANDLE;
        upload.Allocation = nullptr;
    }
}

// ---------------------------------------------------------------------------
// Descriptor sets
// ---------------------------------------------------------------------------

VkDescriptorSet Renderer::CreateDescriptorSet(
    DeviceContext&        dev,
    VkDescriptorPool      pool,
    VkDescriptorSetLayout layout,
    VkImageView           imageView,
    VkSampler             sampler)
{
    VkDescriptorSet set;

    VkDescriptorSetAllocateInfo allocInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
    allocInfo.descriptorPool     = pool;
    allocInfo.descriptorSetCount = 1;
    allocInfo.pSetLayouts        = &layout;
    vkAllocateDescriptorSets(dev.Device, &allocInfo, &set);

    VkDescriptorImageInfo imageInfo{};
    imageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    imageInfo.imageView   = imageView;
    imageInfo.sampler     = sampler;

    VkWriteDescriptorSet write{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
    write.dstSet          = set;
    write.dstBinding      = 0;
    write.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write.descriptorCount = 1;
    write.pImageInfo      = &imageInfo;
    vkUpdateDescriptorSets(dev.Device, 1, &write, 0, nullptr);

    return set;
}

void Renderer::FreeDescriptorSet(
    DeviceContext&   dev,
    VkDescriptorPool pool,
    VkDescriptorSet& set)
{
    if (set == VK_NULL_HANDLE || pool == VK_NULL_HANDLE) return;
    vkFreeDescriptorSets(dev.Device, pool, 1, &set);
    set = VK_NULL_HANDLE;
}

// ---------------------------------------------------------------------------
// Samplers
// ---------------------------------------------------------------------------

VkSampler Renderer::CreateSampler(DeviceContext& dev, const VkSamplerCreateInfo& info) {
    VkSampler sampler = VK_NULL_HANDLE;
    VK_OK(vkCreateSampler(dev.Device, &info, nullptr, &sampler));
    return sampler;
}

} // namespace SF
