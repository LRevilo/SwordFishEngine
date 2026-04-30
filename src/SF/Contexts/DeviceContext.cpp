#include "SF/Contexts/DeviceContext.h"
#include "SF/Renderer/RenderUtils.h"

#include <volk.h>
#include <iostream>
#include <vector>
#include <set>
#include <string>

#include "SF/Core/Log.h"   

namespace SF {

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

        // First dedicated compute family goes to ComputeFamily
        // Second dedicated compute family goes to PhysicsFamily
        if (hasCompute && !hasGraphics) {
            if (!indices.ComputeFamily.has_value())
                indices.ComputeFamily = i;
            else if (!indices.PhysicsFamily.has_value() && i != indices.ComputeFamily.value())
                indices.PhysicsFamily = i;
        }
    }

    // Fallback — if no dedicated transfer family found, use graphics family
    if (!indices.TransferFamily.has_value() && indices.GraphicsFamily.has_value())
        indices.TransferFamily = indices.GraphicsFamily;

    // Fallback — if no dedicated compute family found, use graphics family
    if (!indices.ComputeFamily.has_value() && indices.GraphicsFamily.has_value())
        indices.ComputeFamily = indices.GraphicsFamily; 

    // Fallback — share compute family if no dedicated physics family (if no compute family, falls back to graphics family)
    if (!indices.PhysicsFamily.has_value() && indices.ComputeFamily.has_value())
        indices.PhysicsFamily = indices.ComputeFamily;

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


        uint32_t extCount;
        vkEnumerateDeviceExtensionProperties(device, nullptr, &extCount, nullptr);
        std::vector<VkExtensionProperties> availableExts(extCount);
        vkEnumerateDeviceExtensionProperties(device, nullptr, &extCount, availableExts.data());

        bool hasAtomicFloat2 = false;
        for (auto& ext : availableExts) {
            if (strcmp(ext.extensionName, VK_EXT_SHADER_ATOMIC_FLOAT_2_EXTENSION_NAME) == 0) {
                hasAtomicFloat2 = true;
                break;
            }
        }


        LOG("  - Atomic Float2:            " + std::string(hasAtomicFloat2 ? "PASS" : "FAIL")); 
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
    uint32_t physicsFam  = qf.PhysicsFamily.value();
    
    bool dedicatedCompute = qf.HasDedicatedCompute();
    bool dedicatedPhysics = qf.HasDedicatedPhysics();

    // clamp to what hardware supports
    uint32_t familyCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(ctx.PhysicalDevice, &familyCount, nullptr);
    std::vector<VkQueueFamilyProperties> families(familyCount);
    vkGetPhysicalDeviceQueueFamilyProperties(ctx.PhysicalDevice, &familyCount, families.data());

    float gfxPriorities[]      = { 1.f, 1.f, 1.f, 1.f, 1.f };
    float transferPriorities[] = { 1.f };
    float computePriorities[]  = { 1.f, 1.f };
    float physicsPriorities[]  = { 1.f };

    std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;

    auto AddQueue = [&](uint32_t family, uint32_t count, const float* priorities) {
        count = std::min(count, families[family].queueCount);
        VkDeviceQueueCreateInfo info{ VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO };
        info.queueFamilyIndex = family;
        info.queueCount       = count;
        info.pQueuePriorities = priorities;
        queueCreateInfos.push_back(info);
    };

    if (!dedicatedCompute)
    {
        // render(0) UI(1) present(2) compute(3) physics(4)
        AddQueue(gfxFam,      5, gfxPriorities);
        AddQueue(transferFam, 1, transferPriorities);
    }
    else if (!dedicatedPhysics)
    {
        // compute(0) physics(1) share compute family
        AddQueue(gfxFam,      3, gfxPriorities);
        AddQueue(transferFam, 1, transferPriorities);
        AddQueue(computeFam,  2, computePriorities);
    }
    else
    {
        // all separate
        AddQueue(gfxFam,      3, gfxPriorities);
        AddQueue(transferFam, 1, transferPriorities);
        AddQueue(computeFam,  1, computePriorities);
        AddQueue(physicsFam,  1, physicsPriorities);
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


    VkPhysicalDeviceShaderAtomicFloatFeaturesEXT atomicFloatFeatures{};
    atomicFloatFeatures.sType                    = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ATOMIC_FLOAT_FEATURES_EXT;
    atomicFloatFeatures.shaderBufferFloat32AtomicAdd = VK_TRUE;     



    std::vector<const char*> extensions = { 
        VK_KHR_SWAPCHAIN_EXTENSION_NAME,
        VK_EXT_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME, 
        VK_EXT_SHADER_ATOMIC_FLOAT_EXTENSION_NAME,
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
        features14,
        atomicFloatFeatures
        );   

                                                                                //
    if (VK_OK(vkCreateDevice(ctx.PhysicalDevice, &createInfo, nullptr, &ctx.Device))) {
        volkLoadDevice(ctx.Device);

        VkDevice dev = ctx.Device;
        ctx.Deletions.PushFunction([dev]() {
            vkDestroyDevice(dev, nullptr);
        });
    }

    // Fetch queue handles
    vkGetDeviceQueue(ctx.Device, gfxFam,      0, &ctx.RenderQueue);
    vkGetDeviceQueue(ctx.Device, gfxFam,      1, &ctx.UIQueue);
    vkGetDeviceQueue(ctx.Device, gfxFam,      2, &ctx.PresentQueue);
    vkGetDeviceQueue(ctx.Device, transferFam, 0, &ctx.UploadQueue);
    
    if (!dedicatedCompute)
    {
        vkGetDeviceQueue(ctx.Device, gfxFam, 3, &ctx.ComputeQueue);
        vkGetDeviceQueue(ctx.Device, gfxFam, 4, &ctx.PhysicsQueue);
    }
    else if (!dedicatedPhysics)
    {
        vkGetDeviceQueue(ctx.Device, computeFam, 0, &ctx.ComputeQueue);
        vkGetDeviceQueue(ctx.Device, computeFam, 1, &ctx.PhysicsQueue);
    }
    else
    {
        vkGetDeviceQueue(ctx.Device, computeFam, 0, &ctx.ComputeQueue);
        vkGetDeviceQueue(ctx.Device, physicsFam, 0, &ctx.PhysicsQueue);
    }
    
    LOG("Queue Configuration:");
    LOG("  RenderQueue:  Family {}, Index 0", gfxFam);
    LOG("  UIQueue:      Family {}, Index 1", gfxFam);
    LOG("  PresentQueue: Family {}, Index 2", gfxFam);
    LOG("  UploadQueue:  Family {}, Index 0 {}", transferFam, qf.HasDedicatedTransfer() ? "(dedicated)" : "(shared with graphics)");
    
    if (!dedicatedCompute)
    {
        LOG("  ComputeQueue: Family {}, Index 3 (shared with graphics)", gfxFam);
        LOG("  PhysicsQueue: Family {}, Index 4 (shared with graphics)", gfxFam);
    }
    else if (!dedicatedPhysics)
    {
        LOG("  ComputeQueue: Family {}, Index 0 (dedicated)", computeFam);
        LOG("  PhysicsQueue: Family {}, Index 1 (shared compute family, separate queue)", computeFam);
    }
    else
    {
        LOG("  ComputeQueue: Family {}, Index 0 (dedicated)", computeFam);
        LOG("  PhysicsQueue: Family {}, Index 0 (dedicated)", physicsFam);
    }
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
    allocatorInfo.vulkanApiVersion = VK_API_VERSION_1_4;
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

} // namespace SF
