#pragma once
#include <volk.h>
#include <unordered_map>

namespace SF {

enum class PhysicsProfileSlot : uint32_t {
    Bounds        = 0,
    GridCount     = 1,
    GridPrefixSum = 2,
    GridScatter   = 3,
    Integrate     = 4,
    Collide       = 5,
    Finalise      = 6,
    Count
};

struct PhysicsProfileTimer {
    VkQueryPool Pool      = VK_NULL_HANDLE;
    float       PeriodMs  = 0.0f;
    uint32_t    SlotCount = 0;

    std::unordered_map<uint32_t, float> Results;

    void Init(VkDevice device, VkPhysicalDevice physDevice) {
        SlotCount = (uint32_t)PhysicsProfileSlot::Count * 2;

        VkPhysicalDeviceProperties props{};
        vkGetPhysicalDeviceProperties(physDevice, &props);
        PeriodMs = props.limits.timestampPeriod / 1e6f;

        VkQueryPoolCreateInfo info{};
        info.sType      = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
        info.queryType  = VK_QUERY_TYPE_TIMESTAMP;
        info.queryCount = SlotCount;
        vkCreateQueryPool(device, &info, nullptr, &Pool);
    }

    void Destroy(VkDevice device) {
        if (Pool != VK_NULL_HANDLE)
            vkDestroyQueryPool(device, Pool, nullptr);
    }

    void Reset(VkCommandBuffer cmd) {
        vkCmdResetQueryPool(cmd, Pool, 0, SlotCount);
    }

    void Begin(VkCommandBuffer cmd, PhysicsProfileSlot slot) {
        vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                            Pool, (uint32_t)slot * 2);
    }

    void End(VkCommandBuffer cmd, PhysicsProfileSlot slot) {
        vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
                            Pool, (uint32_t)slot * 2 + 1);
    }

    void ReadBack(VkDevice device) {
        Results.clear();
        uint32_t slotCount = (uint32_t)PhysicsProfileSlot::Count;
        for (uint32_t i = 0; i < slotCount; i++) {
            uint64_t raw[2] = {};
            VkResult result = vkGetQueryPoolResults(device, Pool,
                i * 2, 2, sizeof(raw), raw,
                sizeof(uint64_t), VK_QUERY_RESULT_64_BIT);
            if (result != VK_SUCCESS) continue;
            Results[i] = (raw[1] - raw[0]) * PeriodMs;
        }
    }

    float Ms(PhysicsProfileSlot slot) const {
        auto it = Results.find((uint32_t)slot);
        return it != Results.end() ? it->second : 0.0f;
    }
};

} // namespace SF
