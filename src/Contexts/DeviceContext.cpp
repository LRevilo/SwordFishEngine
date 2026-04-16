#include "DeviceContext.h"
#include "RenderUtils.h"

#include <volk.h>
#include <iostream>
#include <vector>
#include <set>
#include <string>

#include "Log.h"   

// ---------------------------------------------------------------------------
// Internal helpers
// ---------------------------------------------------------------------------

namespace {

VKAPI_ATTR VkBool32 VKAPI_CALL DebugCallback_(
    VkDebugUtilsMessageSeverityFlagBitsEXT      messageSeverity,
    VkDebugUtilsMessageTypeFlagsEXT             messageType,
    const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
    void* pUserData)
{
    if (messageSeverity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)
        LOG_ERROR("Validation: {}", pCallbackData->pMessage);
    else if (messageSeverity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT)
        LOG_WARN("Validation: {}", pCallbackData->pMessage);
    else
        LOG("Validation: {}", pCallbackData->pMessage);

    return VK_FALSE;
}

bool CheckValidationLayerSupport_() {
    uint32_t layerCount;
    vkEnumerateInstanceLayerProperties(&layerCount, nullptr);
    std::vector<VkLayerProperties> availableLayers(layerCount);
    vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data());

    for (const auto& layer : availableLayers) {
        if (strcmp("VK_LAYER_KHRONOS_validation", layer.layerName) == 0) {
            return true;
        }
    }
    return false;
}

void LogQueueFamilies_(VkPhysicalDevice device) {
    uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(device, &count, nullptr);
    std::vector<VkQueueFamilyProperties> families(count);
    vkGetPhysicalDeviceQueueFamilyProperties(device, &count, families.data());

    for (uint32_t i = 0; i < count; i++) {
        auto& f = families[i];
        std::string flags;
        if (f.queueFlags & VK_QUEUE_GRAPHICS_BIT)       flags += "GRAPHICS ";
        if (f.queueFlags & VK_QUEUE_COMPUTE_BIT)         flags += "COMPUTE ";
        if (f.queueFlags & VK_QUEUE_TRANSFER_BIT)        flags += "TRANSFER ";
        if (f.queueFlags & VK_QUEUE_SPARSE_BINDING_BIT)  flags += "SPARSE ";
        if (f.queueFlags & VK_QUEUE_PROTECTED_BIT)       flags += "PROTECTED ";
        LOG("Family {}: count={} flags=[{}]", i, f.queueCount, flags);
    }
}

Renderer::QueueFamilyIndices FindQueueFamilies_(VkPhysicalDevice device, VkSurfaceKHR surface) {  
    LogQueueFamilies_(device);


    Renderer::QueueFamilyIndices indices;

    uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(device, &count, nullptr);
    std::vector<VkQueueFamilyProperties> families(count);
    vkGetPhysicalDeviceQueueFamilyProperties(device, &count, families.data());

    for (uint32_t i = 0; i < count; i++) {
        auto& f = families[i];
        bool hasGraphics  = (f.queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0;
        bool hasCompute   = (f.queueFlags & VK_QUEUE_COMPUTE_BIT)  != 0;
        bool hasTransfer  = (f.queueFlags & VK_QUEUE_TRANSFER_BIT) != 0;

        // Graphics family — must support graphics and have at least 4 queues
        // for render, UI, present, and compute fallback
        if (hasGraphics && !indices.GraphicsFamily.has_value()) {
            if (f.queueCount >= 4)
                indices.GraphicsFamily = i;
            else if (!indices.GraphicsFamily.has_value())
                indices.GraphicsFamily = i; // accept even if fewer queues, we'll clamp
        }

        // Dedicated transfer — transfer only, no graphics bit
        if (hasTransfer && !hasGraphics && !hasCompute) {
            if (!indices.TransferFamily.has_value())
                indices.TransferFamily = i;
        }

        // Dedicated compute — compute only, no graphics bit
        if (hasCompute && !hasGraphics) {
            if (!indices.ComputeFamily.has_value())
                indices.ComputeFamily = i;
        }
    }

    // Fallback — if no dedicated transfer family found, use graphics family
    if (!indices.TransferFamily.has_value() && indices.GraphicsFamily.has_value())
        indices.TransferFamily = indices.GraphicsFamily;

    // Fallback — if no dedicated compute family found, use graphics family
    if (!indices.ComputeFamily.has_value() && indices.GraphicsFamily.has_value())
        indices.ComputeFamily = indices.GraphicsFamily;

    return indices;
}

void CreateInstance_(Renderer::DeviceContext& ctx) {
    ASSERT(volkInitialize() == VK_SUCCESS, "Failed to initialise volk!");

    VkApplicationInfo appInfo{};
    appInfo.sType      = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.apiVersion = VK_API_VERSION_1_4;

    uint32_t sdlCount = 0;
    const char* const* sdlExtensions = SDL_Vulkan_GetInstanceExtensions(&sdlCount);
    ASSERT(sdlExtensions != nullptr,
        "SDL_Vulkan_GetInstanceExtensions failed: " + std::string(SDL_GetError()));

    std::vector<const char*> extensions(sdlExtensions, sdlExtensions + sdlCount);
    extensions.push_back(VK_EXT_SURFACE_MAINTENANCE_1_EXTENSION_NAME);
    extensions.push_back(VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME);

    bool enableValidation = CheckValidationLayerSupport_();
    if (enableValidation) {
        extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
    }

    VkInstanceCreateInfo createInfo{};
    createInfo.sType                   = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo        = &appInfo;
    createInfo.enabledExtensionCount   = static_cast<uint32_t>(extensions.size());
    createInfo.ppEnabledExtensionNames = extensions.data();

    std::vector<const char*> validationLayers;
    if (enableValidation) {
        validationLayers.push_back("VK_LAYER_KHRONOS_validation");
    }
    createInfo.enabledLayerCount   = static_cast<uint32_t>(validationLayers.size());
    createInfo.ppEnabledLayerNames = validationLayers.data();

    if (VK_OK(vkCreateInstance(&createInfo, nullptr, &ctx.Instance))) {
        volkLoadInstance(ctx.Instance);

        VkInstance inst = ctx.Instance;
        ctx.Deletions.PushFunction([inst]() {
            vkDestroyInstance(inst, nullptr);
        });
    }

    LOG("Enabled Instance Extensions:");
    for (const auto& ext : extensions) {
        LOG("  - " + std::string(ext));
    }
}

void SetupDebugMessenger_(Renderer::DeviceContext& ctx) {
    VkDebugUtilsMessengerCreateInfoEXT createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    createInfo.messageSeverity =
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    createInfo.messageType =
        VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT    |
        VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    createInfo.pfnUserCallback = DebugCallback_;

    if (VK_OK(vkCreateDebugUtilsMessengerEXT(ctx.Instance, &createInfo, nullptr, &ctx.DebugMessenger))) {
        VkInstance  inst       = ctx.Instance;
        VkDebugUtilsMessengerEXT messenger = ctx.DebugMessenger;
        ctx.Deletions.PushFunction([inst, messenger]() {
            vkDestroyDebugUtilsMessengerEXT(inst, messenger, nullptr);
        });
    } else {
        LOG("Vulkan extension [VK_EXT_debug_utils] could not create messenger.");
    }
}

void CreateSurface_(Renderer::DeviceContext& ctx) {
    if (SDL_Vulkan_CreateSurface(ctx.Window, ctx.Instance, nullptr, &ctx.Surface)) {
        VkInstance   inst    = ctx.Instance;
        VkSurfaceKHR surface = ctx.Surface;
        ctx.Deletions.PushFunction([inst, surface]() {
            vkDestroySurfaceKHR(inst, surface, nullptr);
        });
    } else {
        LOG("Failed to create SDL3 Vulkan surface: " + std::string(SDL_GetError()));
    }
}

void PickPhysicalDevice_(Renderer::DeviceContext& ctx) {
    uint32_t deviceCount = 0;
    vkEnumeratePhysicalDevices(ctx.Instance, &deviceCount, nullptr);
    ASSERT(deviceCount != 0, "No GPUs support Vulkan!");

    std::vector<VkPhysicalDevice> devices(deviceCount);
    vkEnumeratePhysicalDevices(ctx.Instance, &deviceCount, devices.data());

    for (const auto& device : devices) {
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(device, &props);
        LOG("Evaluating GPU: " + std::string(props.deviceName));

        Renderer::QueueFamilyIndices indices = FindQueueFamilies_(device, ctx.Surface);

        VkPhysicalDeviceDescriptorIndexingFeatures indexingFeatures{};
        indexingFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_FEATURES;
        indexingFeatures.pNext = nullptr;

        VkPhysicalDeviceBufferDeviceAddressFeatures bdaFeatures{};
        bdaFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BUFFER_DEVICE_ADDRESS_FEATURES;
        bdaFeatures.pNext = &indexingFeatures;  // insert before maintenanceFeatures

        VkPhysicalDeviceSwapchainMaintenance1FeaturesKHR maintenanceFeatures{};
        maintenanceFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SWAPCHAIN_MAINTENANCE_1_FEATURES_KHR; 
        maintenanceFeatures.pNext = &bdaFeatures;

        VkPhysicalDeviceDynamicRenderingFeatures dynamicRenderingFeatures{};
        dynamicRenderingFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES;
        dynamicRenderingFeatures.pNext = &maintenanceFeatures;

        VkPhysicalDeviceFeatures2 deviceFeatures2{};
        deviceFeatures2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        deviceFeatures2.pNext = &dynamicRenderingFeatures;

        vkGetPhysicalDeviceFeatures2(device, &deviceFeatures2);
         
        LOG("  - Queue Support:            " + std::string(indices.IsComplete()                                                    ? "PASS" : "FAIL"));
        LOG("  - Dynamic Rendering:        " + std::string(dynamicRenderingFeatures.dynamicRendering                               ? "PASS" : "FAIL"));
        LOG("  - Maintenance1:             " + std::string(maintenanceFeatures.swapchainMaintenance1                               ? "PASS" : "FAIL"));
        LOG("  - Buffer Device Address:    " + std::string(bdaFeatures.bufferDeviceAddress                                         ? "PASS" : "FAIL"));
        LOG("  - Shader Int64:             " + std::string(deviceFeatures2.features.shaderInt64                                    ? "PASS" : "FAIL"));
        LOG("  - Partially Bound:          " + std::string(indexingFeatures.descriptorBindingPartiallyBound                        ? "PASS" : "FAIL"));
        LOG("  - Update After Bind:        " + std::string(indexingFeatures.descriptorBindingSampledImageUpdateAfterBind           ? "PASS" : "FAIL"));
        LOG("  - Runtime Descriptor Array: " + std::string(indexingFeatures.runtimeDescriptorArray                                 ? "PASS" : "FAIL"));
        LOG("  - Dedicated Transfer:       " + std::string(indices.HasDedicatedTransfer()                                          ? "YES"  : "NO (using graphics family)"));
        LOG("  - Dedicated Compute:        " + std::string(indices.HasDedicatedCompute()                                           ? "YES"  : "NO (using graphics family)"));
        LOG("  - Update Unused While Pending: " + std::string(indexingFeatures.descriptorBindingUpdateUnusedWhilePending           ? "PASS" : "FAIL"));
        LOG("  - NonUniform Indexing: " + std::string(indexingFeatures.shaderSampledImageArrayNonUniformIndexing                   ? "PASS" : "FAIL"));
        if (indices.IsComplete() &&
            dynamicRenderingFeatures.dynamicRendering &&
            maintenanceFeatures.swapchainMaintenance1 &&
            bdaFeatures.bufferDeviceAddress &&
            indexingFeatures.descriptorBindingPartiallyBound &&
            indexingFeatures.descriptorBindingSampledImageUpdateAfterBind &&
            indexingFeatures.runtimeDescriptorArray &&
            //indexingFeatures.descriptorBindingUpdateUnusedWhilePending &&
            //indexingFeatures.shaderSampledImageArrayNonUniformIndexing &&
            deviceFeatures2.features.shaderInt64
            ) {
            ctx.PhysicalDevice  = device;
            ctx.QueueFamilies   = indices;
            LOG("Selected GPU: " + std::string(props.deviceName));
            break;
        }
    }

    ASSERT(ctx.PhysicalDevice != VK_NULL_HANDLE,
        "Failed to find a GPU with required queue families and features!");
}

void CreateLogicalDevice_(Renderer::DeviceContext& ctx) {
    auto& qf = ctx.QueueFamilies;
    uint32_t gfxFam      = qf.GraphicsFamily.value();
    uint32_t transferFam = qf.TransferFamily.value();
    uint32_t computeFam  = qf.ComputeFamily.value();

    // How many graphics queues do we need from the graphics family?
    // render(0), UI(1), present(2), compute fallback(3 if no dedicated compute)
    uint32_t gfxQueueCount = qf.HasDedicatedCompute() ? 3 : 4;

    // Clamp to what the hardware actually supports
    uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(ctx.PhysicalDevice, &count, nullptr);
    std::vector<VkQueueFamilyProperties> families(count);
    vkGetPhysicalDeviceQueueFamilyProperties(ctx.PhysicalDevice, &count, families.data());
    gfxQueueCount = std::min(gfxQueueCount, families[gfxFam].queueCount);

    float gfxPriorities[]      = { 1.f, 1.0f, 1.f, 1.0f }; // Render, UI, Present, compute
    float transferPriorities[]  = { 1.0f };
    float computePriorities[]   = { 1.0f };

    // Use a set to avoid requesting the same family twice
    std::set<uint32_t> uniqueFamilies = { gfxFam, transferFam, computeFam };
    std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;

    for (uint32_t family : uniqueFamilies) {
        VkDeviceQueueCreateInfo info{ VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO };
        info.queueFamilyIndex = family;
        if (family == gfxFam) {
            info.queueCount      = gfxQueueCount;
            info.pQueuePriorities = gfxPriorities;
        } else if (family == transferFam) {
            info.queueCount      = 1;
            info.pQueuePriorities = transferPriorities;
        } else {
            info.queueCount      = 1;
            info.pQueuePriorities = computePriorities;
        }
        queueCreateInfos.push_back(info);
    }

    VkPhysicalDeviceFeatures deviceFeatures{};
    deviceFeatures.samplerAnisotropy = VK_TRUE;
    deviceFeatures.shaderInt64       = VK_TRUE;
    deviceFeatures.multiDrawIndirect = VK_TRUE;

    VkPhysicalDeviceDescriptorIndexingFeatures indexingFeatures{};
    indexingFeatures.sType                                         = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_FEATURES;
    indexingFeatures.descriptorBindingPartiallyBound               = VK_TRUE;
    indexingFeatures.descriptorBindingSampledImageUpdateAfterBind  = VK_TRUE;
    indexingFeatures.runtimeDescriptorArray                        = VK_TRUE;
    //indexingFeatures.descriptorBindingUpdateUnusedWhilePending     = VK_TRUE;
    //indexingFeatures.shaderSampledImageArrayNonUniformIndexing     = VK_TRUE;

    VkPhysicalDeviceBufferDeviceAddressFeatures bdaFeatures{};
    bdaFeatures.sType               = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BUFFER_DEVICE_ADDRESS_FEATURES;
    bdaFeatures.bufferDeviceAddress = VK_TRUE;


    VkPhysicalDeviceTimelineSemaphoreFeatures timelineFeatures{};
    timelineFeatures.sType             = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TIMELINE_SEMAPHORE_FEATURES;
    timelineFeatures.timelineSemaphore = VK_TRUE; 


    VkPhysicalDeviceSwapchainMaintenance1FeaturesKHR maintenanceFeatures{};
    maintenanceFeatures.sType                 = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SWAPCHAIN_MAINTENANCE_1_FEATURES_KHR;
    maintenanceFeatures.swapchainMaintenance1 = VK_TRUE;


    // VkPhysicalDeviceDynamicRenderingFeatures dynamicRenderingFeatures{};
    // dynamicRenderingFeatures.sType            = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES;
    // dynamicRenderingFeatures.dynamicRendering = VK_TRUE;

    VkPhysicalDeviceVulkan13Features features13{};
    features13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
    features13.shaderDemoteToHelperInvocation = VK_TRUE; 
    features13.dynamicRendering               = VK_TRUE;    

    VkPhysicalDeviceVulkan14Features features14{};
    features14.sType          = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES;
    features14.pushDescriptor = VK_TRUE;

    std::vector<const char*> extensions = { 
        VK_KHR_SWAPCHAIN_EXTENSION_NAME,
        VK_EXT_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME

    };

    VkDeviceCreateInfo createInfo{};
    createInfo.sType                   = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    createInfo.queueCreateInfoCount    = static_cast<uint32_t>(queueCreateInfos.size());
    createInfo.pQueueCreateInfos       = queueCreateInfos.data();
    
    createInfo.enabledExtensionCount   = static_cast<uint32_t>(extensions.size());
    createInfo.ppEnabledExtensionNames = extensions.data();
    createInfo.pEnabledFeatures        = &deviceFeatures;

    Renderer::Device::ChainFeatures(&createInfo,
        maintenanceFeatures,
        timelineFeatures,
        bdaFeatures,
        indexingFeatures,
        features13,
        features14);   

                                                                                //
    if (VK_OK(vkCreateDevice(ctx.PhysicalDevice, &createInfo, nullptr, &ctx.Device))) {
        volkLoadDevice(ctx.Device);

        VkDevice dev = ctx.Device;
        ctx.Deletions.PushFunction([dev]() {
            vkDestroyDevice(dev, nullptr);
        });
    }

    // Fetch all queue handles
    vkGetDeviceQueue(ctx.Device, gfxFam, 0, &ctx.RenderQueue);
    vkGetDeviceQueue(ctx.Device, gfxFam, std::min(1u, gfxQueueCount - 1), &ctx.UIQueue);
    vkGetDeviceQueue(ctx.Device, gfxFam, std::min(2u, gfxQueueCount - 1), &ctx.PresentQueue);
    vkGetDeviceQueue(ctx.Device, transferFam, 0, &ctx.UploadQueue);

    if (qf.HasDedicatedCompute())
        vkGetDeviceQueue(ctx.Device, computeFam, 0, &ctx.ComputeQueue);
    else
        vkGetDeviceQueue(ctx.Device, gfxFam, std::min(3u, gfxQueueCount - 1), &ctx.ComputeQueue);

    LOG("Queue Configuration:");
    LOG("  RenderQueue:  Family " + std::to_string(gfxFam)      + ", Index 0");
    LOG("  UIQueue:      Family " + std::to_string(gfxFam)      + ", Index 1");
    LOG("  PresentQueue: Family " + std::to_string(gfxFam)      + ", Index 2");
    LOG("  UploadQueue:  Family " + std::to_string(transferFam) + ", Index 0" +
        std::string(qf.HasDedicatedTransfer() ? " (dedicated)" : " (shared)"));
    LOG("  ComputeQueue: Family " + std::to_string(computeFam)  + ", Index 0" +
        std::string(qf.HasDedicatedCompute()  ? " (dedicated)" : " (shared)"));
}

void CreateAllocator_(Renderer::DeviceContext& ctx) {
    VmaVulkanFunctions vmaFunctions{};
    vmaFunctions.vkGetInstanceProcAddr               = vkGetInstanceProcAddr;
    vmaFunctions.vkGetDeviceProcAddr                 = vkGetDeviceProcAddr;
    vmaFunctions.vkGetPhysicalDeviceMemoryProperties = vkGetPhysicalDeviceMemoryProperties;
    vmaFunctions.vkAllocateMemory                    = vkAllocateMemory;
    vmaFunctions.vkFreeMemory                        = vkFreeMemory;
    vmaFunctions.vkMapMemory                         = vkMapMemory;
    vmaFunctions.vkUnmapMemory                       = vkUnmapMemory;
    vmaFunctions.vkFlushMappedMemoryRanges           = vkFlushMappedMemoryRanges;
    vmaFunctions.vkInvalidateMappedMemoryRanges      = vkInvalidateMappedMemoryRanges;
    vmaFunctions.vkBindBufferMemory                  = vkBindBufferMemory;
    vmaFunctions.vkBindImageMemory                   = vkBindImageMemory;
    vmaFunctions.vkGetBufferMemoryRequirements       = vkGetBufferMemoryRequirements;
    vmaFunctions.vkGetImageMemoryRequirements        = vkGetImageMemoryRequirements;
    vmaFunctions.vkCreateBuffer                      = vkCreateBuffer;
    vmaFunctions.vkDestroyBuffer                     = vkDestroyBuffer;
    vmaFunctions.vkCreateImage                       = vkCreateImage;
    vmaFunctions.vkDestroyImage                      = vkDestroyImage;
    vmaFunctions.vkCmdCopyBuffer                     = vkCmdCopyBuffer;

    VmaAllocatorCreateInfo allocatorInfo{};
    allocatorInfo.vulkanApiVersion = VK_API_VERSION_1_3;
    allocatorInfo.physicalDevice   = ctx.PhysicalDevice;
    allocatorInfo.device           = ctx.Device;
    allocatorInfo.instance         = ctx.Instance;
    allocatorInfo.pVulkanFunctions = &vmaFunctions;
    allocatorInfo.flags |= VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT;     

    if (VK_OK(vmaCreateAllocator(&allocatorInfo, &ctx.Allocator))) {
        VmaAllocator alloc = ctx.Allocator;
        ctx.Deletions.PushFunction([alloc]() {
            vmaDestroyAllocator(alloc);
        });
    }
}

} // anonymous namespace

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------
namespace Renderer {namespace Device {
void InitContext(DeviceContext& ctx, SDL_Window* window) {
    ctx.Window = window;

    CreateInstance_(ctx);
    SetupDebugMessenger_(ctx);
    CreateSurface_(ctx);
    PickPhysicalDevice_(ctx);
    CreateLogicalDevice_(ctx);
    CreateAllocator_(ctx);

    ctx.Deletions.PushFunction([&ctx]() {
        Renderer::DestroyImmediateContext(ctx.Immediate, ctx);
    });
}

void DestroyContext(DeviceContext& ctx) {
    LOG("DestroyContext Device");
    ctx.Deletions.Flush();
}  

}}