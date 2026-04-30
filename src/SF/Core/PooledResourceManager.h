#pragma once
#include <vector>
#include <cstdint>
#include <iostream>
#include <thread>
#include <algorithm>
#include "SF/Core/PoolSpan.h"
#include "SF/Core/RingBuffer.h"

namespace SF {

template<typename CommandType, typename ResourceType, uint32_t Capacity, size_t BufferSize = 128>
class PooledResourceManager
{
public:

    struct CommandPacket
    {
        uint64_t                 SyncID;
        std::vector<CommandType> Commands;
    };

    PooledResourceManager()
    {
        m_FreeList.push_back({ 0, Capacity });
        m_Resources.resize(Capacity);
        m_Capacity = Capacity;
    }

    // -----------------------------------------------------------------------
    // Thread A
    // -----------------------------------------------------------------------

    // Acquire a single slot
    PoolSpan<ResourceType> Acquire()
    {
        return Allocate_(1);
    }

    // Acquire a contiguous span of slots
    PoolSpan<ResourceType> AcquireSpan(uint32_t count)
    {
        return Allocate_(count);
    }

    // Pop recycled spans back into the free list
    void PopRecycles()
    {
        std::vector<PoolSpan<ResourceType>> batch;
        while (m_RecycleBuffer.pop(batch))
            for (auto& span : batch)
                Free_(span);
    }

    // Thread A
    uint32_t GetCapacity() const { return Capacity; }

    // Queue a command
    void AddCommand(CommandType cmd)
    {
        m_PendingCommands.push_back(std::move(cmd));
    }

    // Commit commands to Thread B
    void CommitCommands(uint64_t syncID = 0)
    {
        if (m_PendingCommands.empty()) return;

        CommandPacket packet;
        packet.SyncID   = syncID;
        packet.Commands = std::move(m_PendingCommands);

        if (!m_CommandBuffer.push(std::move(packet)))
        {
            std::cout << "PooledResourceManager: Command buffer full, stalling." << std::endl;
            while (!m_CommandBuffer.push(std::move(packet)))
                std::this_thread::yield();
        }

        m_PendingCommands.clear();
    }

    // -----------------------------------------------------------------------
    // Thread B
    // -----------------------------------------------------------------------

    // Peek at next packet without consuming
    const CommandPacket* PeekCommandPacket()
    {   
        ProcessGrows_();
        return m_CommandBuffer.peek();
    }

    // Retrieve next command packet
    bool GetNextCommandPacket(CommandPacket& outPacket)
    {   
        ProcessGrows_();
        return m_CommandBuffer.pop(outPacket);
    }

    // Deferred packet support
    void AddDeferredPacket(CommandPacket packet)
    {
        m_DeferredCommands.push_back(std::move(packet));
    }

    std::vector<CommandPacket> FlushDeferred(uint64_t syncID)
    {
        std::vector<CommandPacket> ready;
        auto it = m_DeferredCommands.begin();
        while (it != m_DeferredCommands.end())
        {
            if (it->SyncID <= syncID)
            {
                ready.push_back(std::move(*it));
                it = m_DeferredCommands.erase(it);
            }
            else ++it;
        }
        return ready;
    }

    // Queue a span for recycling back to Thread A
    void AddRecycle(PoolSpan<ResourceType> span)
    {
        m_PendingRecycles.push_back(span);
    }

    // Commit recycled spans to Thread A
    void CommitRecycles()
    {
        if (m_PendingRecycles.empty()) return;

        if (!m_RecycleBuffer.push(std::move(m_PendingRecycles)))
        {
            std::cout << "PooledResourceManager: Recycle buffer full, stalling." << std::endl;
            while (!m_RecycleBuffer.push(std::move(m_PendingRecycles)))
                std::this_thread::yield();
        }

        m_PendingRecycles.clear();
    }

    // Resource access
    ResourceType& Get(uint32_t index)             { return m_Resources[index]; }
    const ResourceType& Get(uint32_t index) const { return m_Resources[index]; }

    bool Exists(uint32_t index) const { return index < m_Resources.size(); }
    uint32_t Size() const {return m_Resources.size();}


    // Iteration
    auto begin() { return m_Resources.begin(); }
    auto end()   { return m_Resources.end();   }
    auto begin() const { return m_Resources.begin(); }
    auto end()   const { return m_Resources.end();   }

private:

    // -----------------------------------------------------------------------
    // Free list — Thread A only
    // -----------------------------------------------------------------------
    PoolSpan<ResourceType> Allocate_(uint32_t count)
    {
        for (auto it = m_FreeList.begin(); it != m_FreeList.end(); ++it)
        {
            if (it->Count >= count)
            {
                uint32_t start = it->Start;
                it->Count -= count;
                it->Start += count;
                if (it->Count == 0)
                    m_FreeList.erase(it);
                return { start, count };
            }
        }
        if (!m_AllowGrowth) return {};

        uint32_t newCapacity = std::max(
            (uint32_t)(m_Capacity * 1.5f),
            m_Capacity + count
        );

        uint32_t start = m_Capacity;
        uint32_t added = newCapacity - m_Capacity;
        m_Capacity = newCapacity;
        m_TargetCapacity.store(newCapacity, std::memory_order_release);
        if (added > count)
            Free_({ start + count, added - count });

        return { start, count };
    }

    void Free_(PoolSpan<ResourceType> span)
    {
        auto it = std::lower_bound(m_FreeList.begin(), m_FreeList.end(),
            span, [](const PoolSpan<ResourceType>& a, const PoolSpan<ResourceType>& b)
            { return a.Start < b.Start; });
        m_FreeList.insert(it, span);

        for (size_t i = 0; i + 1 < m_FreeList.size(); )
        {
            if (m_FreeList[i].Start + m_FreeList[i].Count == m_FreeList[i + 1].Start)
            {
                m_FreeList[i].Count += m_FreeList[i + 1].Count;
                m_FreeList.erase(m_FreeList.begin() + i + 1);
            }
            else ++i;
        }
    }

    // -----------------------------------------------------------------------
    // Data
    // -----------------------------------------------------------------------

    // Thread A — free list allocator
    std::vector<PoolSpan<ResourceType>> m_FreeList;
    uint32_t m_Capacity; 

    // Thread A Signals new capacity
    // Thread B Grows before processing any commands
    // Might be a bit dodgy, will need to have another look at this
    bool m_AllowGrowth = false;
    std::atomic<uint32_t> m_TargetCapacity{ Capacity }; 
    void ProcessGrows_()
    {
        if (!m_AllowGrowth) return;
        uint32_t target = m_TargetCapacity.load(std::memory_order_acquire);
        if (target > (uint32_t)m_Resources.size())
            m_Resources.resize(target);
    }

    // Thread A — pending commands
    std::vector<CommandType>              m_PendingCommands;
    RingBuffer<CommandPacket, BufferSize> m_CommandBuffer;

    // Thread A — recycle consumer
    RingBuffer<std::vector<PoolSpan<ResourceType>>, BufferSize> m_RecycleBuffer;

    // Thread B — resource storage
    std::vector<ResourceType> m_Resources;

    // Thread B — deferred commands
    std::vector<CommandPacket> m_DeferredCommands;

    // Thread B — pending recycles
    std::vector<PoolSpan<ResourceType>> m_PendingRecycles;
};

} // namespace SF
