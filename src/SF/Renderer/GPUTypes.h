#pragma once
#include <volk.h>
#include <vk_mem_alloc.h>
#include <RmlUi/Core/Header.h>
#include <RmlUi/Core/Types.h>


#include "SF/Renderer/RendererTypes.h"

namespace SF {

// Temporary migration shim.
// These aliases let existing code keep compiling while moving
// call sites over to the Renderer:: namespace incrementally.
// Remove each alias once nothing outside Renderer/ references it directly.
using AllocatedBuffer      = Renderer::AllocatedBuffer;
using AllocatedImage       = Renderer::AllocatedImage;
using StagingBuffer        = Renderer::PendingUpload;
using DeletionQueue        = Renderer::DeletionQueue;
using VkQueueFamilyIndices = Renderer::QueueFamilyIndices;   


//  struct StagingBuffer {
//      VkBuffer Buffer = VK_NULL_HANDLE;
//      VmaAllocation Allocation = nullptr;
//  };
//  
//  
//  struct AllocatedBuffer {
//      VkBuffer Buffer;
//      VmaAllocation Allocation;
//      VkDeviceSize Size;
//      void* pMappedData = nullptr;
//  };
//  
//  struct AllocatedImage {
//      VkImage Image;
//      VkImageView ImageView;
//      VmaAllocation Allocation;
//      VkExtent3D Extent;
//      VkFormat Format;
//  };

struct alignas(16) RmlPushConstants {
    Maths::Mat4 Transform;
};

} // namespace SF
