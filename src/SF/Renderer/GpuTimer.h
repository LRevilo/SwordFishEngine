#pragma once
#include <volk.h>
#include <vector>
#include <unordered_map>
#include <unordered_set>

namespace SF {

enum class GpuTimerSlot : uint32_t {
    DepthPrePass = 0,
    MainPass     = 1,
    Count
};

struct GpuTimer {
    std::vector<VkQueryPool>            Pools;        // one per frame context
    std::vector<bool>                   PoolReady;    // one per frame context
    std::unordered_map<uint32_t, float> Results;      // slot -> ms
    std::vector<std::unordered_set<uint32_t>> WrittenSlots; // one per frame context

    uint32_t SlotCount = 0;
    float    PeriodMs  = 0.0f;

    void Init(VkDevice device, VkPhysicalDevice physDevice, uint32_t frameCount) {
        uint32_t slotCount = (uint32_t)GpuTimerSlot::Count;
        SlotCount = slotCount * 2;

        Pools.resize(frameCount, VK_NULL_HANDLE);
        PoolReady.resize(frameCount, false);
        WrittenSlots.resize(frameCount);
        VkPhysicalDeviceProperties props{};
        vkGetPhysicalDeviceProperties(physDevice, &props);
        PeriodMs = props.limits.timestampPeriod / 1e6f;

        VkQueryPoolCreateInfo info{};
        info.sType      = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
        info.queryType  = VK_QUERY_TYPE_TIMESTAMP;
        info.queryCount = SlotCount;

        for (uint32_t i = 0; i < frameCount; i++)
            vkCreateQueryPool(device, &info, nullptr, &Pools[i]);
    }

    void Destroy(VkDevice device) {
        for (auto pool : Pools)
            if (pool != VK_NULL_HANDLE)
                vkDestroyQueryPool(device, pool, nullptr);
    }

    void Reset(VkCommandBuffer cmd, uint32_t frameIndex) {
        vkCmdResetQueryPool(cmd, Pools[frameIndex], 0, SlotCount);
        WrittenSlots[frameIndex].clear();
    }

    void Begin(VkCommandBuffer cmd, uint32_t frameIndex, uint32_t slotPair) {
        vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                            Pools[frameIndex], slotPair * 2);
    }

    void End(VkCommandBuffer cmd, uint32_t frameIndex, uint32_t slotPair) {
        vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
                            Pools[frameIndex], slotPair * 2 + 1);
        WrittenSlots[frameIndex].insert(slotPair);
    }

    void SetReady(uint32_t frameIndex) { PoolReady[frameIndex] = true; }

    void ReadBack(VkDevice device, uint32_t frameIndex) {
        if (!PoolReady[frameIndex]) return;
        Results.clear();
        for (uint32_t slot : WrittenSlots[frameIndex]) {
            uint64_t raw[2] = {};
            VkResult result = vkGetQueryPoolResults(device, Pools[frameIndex],
                slot * 2, 2,
                sizeof(raw), raw,
                sizeof(uint64_t), VK_QUERY_RESULT_64_BIT);
    
            if (result != VK_SUCCESS) continue; // not ready, skip
            Results[slot] = (raw[1] - raw[0]) * PeriodMs;
        }
    }

    float Ms(uint32_t slotPair) const {
        auto it = Results.find(slotPair);
        return it != Results.end() ? it->second : 0.0f;
    }
};

} // namespace SF
