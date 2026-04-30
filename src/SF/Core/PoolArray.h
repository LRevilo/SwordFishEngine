#pragma once
#include "SF/Core/PoolSpan.h"
#include <vector>
#include <cstdint>
#include <algorithm>

namespace SF {



// A fixed-capacity pool of T with contiguous block allocation, reference counting,
// and deferred destruction. Slots are never moved — indices are stable for lifetime.
// If allowGrowth is false (default), allocation beyond capacity returns INVALID_ID.
// If allowGrowth is true, the pool grows by 1.5x when full.
template<typename T>
class PoolArray
{
public:

    // Constructs the pool with a given capacity.
    // If allowGrowth is true, the pool will grow when full.
    PoolArray(uint32_t capacity, bool allowGrowth = false)
        : m_Capacity(capacity)
        , m_AllowGrowth(allowGrowth) {
        m_Data.reserve(capacity);
        m_Data.resize(capacity);
        m_FreeList.push_back({ 0, capacity });
    }

    // Allocates a single slot. Returns INVALID_ID if the pool is full and growth is disabled.
    uint32_t Allocate() {
        uint32_t id = Allocate_(1);
        if (id == INVALID_ID) return INVALID_ID;
        GrowMeta_(id + 1);
        m_Meta[id].RefCount = 0;
        m_Meta[id].State    = SlotState::Active;
        return id;
    }

    // Allocates a contiguous block of 'count' slots.
    // Returns an invalid PoolSpan if no contiguous block is available.
    PoolSpan<T> AllocateSpan(uint32_t count) {
        uint32_t start = Allocate_(count);
        if (start == INVALID_ID) return {};
        GrowMeta_(start + count);
        for (uint32_t i = start; i < start + count; i++) {
            m_Meta[i].RefCount = 0;
            m_Meta[i].State    = SlotState::Active;
        }
        return { start, count };
    }

    // Increments the reference count for a single slot.
    void AddRef(uint32_t id) { m_Meta[id].RefCount++; }

    // Increments the reference count for all slots in a span.
    void AddRef(PoolSpan<T> span) {
        for (uint32_t i = span.Start; i < span.Start + span.Count; i++)
            m_Meta[i].RefCount++;
    }

    // Decrements the reference count for a single slot.
    // If the ref count reaches 0 and the slot is pending destruction, frees it immediately.
    void Release(uint32_t id) {
        if (m_Meta[id].RefCount > 0) m_Meta[id].RefCount--;
        if (m_Meta[id].RefCount == 0 && m_Meta[id].State == SlotState::PendingDestroy)
            Free_(id, 1);
    }

    // Decrements the reference count for all slots in a span.
    // If the ref count reaches 0 and the span is pending destruction, frees it immediately.
    void Release(PoolSpan<T> span) {
        for (uint32_t i = span.Start; i < span.Start + span.Count; i++)
            if (m_Meta[i].RefCount > 0) m_Meta[i].RefCount--;
        if (m_Meta[span.Start].RefCount == 0 && m_Meta[span.Start].State == SlotState::PendingDestroy)
            Free_(span.Start, span.Count);
    }

    // Marks a single slot as pending destruction.
    // If the ref count is already 0, frees it immediately.
    // Otherwise, the slot will be freed when the last reference is released.
    void Destroy(uint32_t id) {
        m_Meta[id].State = SlotState::PendingDestroy;
        if (m_Meta[id].RefCount == 0)
            Free_(id, 1);
    }

    // Marks all slots in a span as pending destruction.
    // If the ref count is already 0, frees the span immediately.
    void Destroy(PoolSpan<T> span) {
        for (uint32_t i = span.Start; i < span.Start + span.Count; i++)
            m_Meta[i].State = SlotState::PendingDestroy;
        if (m_Meta[span.Start].RefCount == 0)
            Free_(span.Start, span.Count);
    }

    // Returns true if the slot at 'id' is active and matches the given generation.
    // Use this to detect stale handles — if the slot was destroyed and reallocated,
    // the generation will have incremented and this will return false.
    bool IsValid(uint32_t id, uint32_t generation) const {
        if (id >= m_Meta.size()) return false;
        return m_Meta[id].State      == SlotState::Active &&
               m_Meta[id].Generation == generation;
    }

    // Returns the current generation of a slot.
    // Store this alongside an ID to later detect if the slot has been recycled.
    uint32_t GetGeneration(uint32_t id) const {
        if (id >= m_Meta.size()) return 0;
        return m_Meta[id].Generation;
    }

    // Direct access to slot data by index.
    T&       operator[](uint32_t id)       { return m_Data[id]; }
    const T& operator[](uint32_t id) const { return m_Data[id]; }

    // Returns the current maximum capacity of the pool.
    uint32_t GetCapacity() const { return m_Capacity; }

    // Returns the total number of free slots across all free blocks.
    uint32_t FreeCount() const {
        uint32_t free = 0;
        for (auto& b : m_FreeList) free += b.Count;
        return free;
    }

    // Returns the number of slots currently allocated.
    uint32_t UsedCount() const { return m_Capacity - FreeCount(); }

private:

    enum class SlotState : uint8_t { Free, Active, PendingDestroy };

    struct SlotMeta {
        uint32_t  RefCount   = 0;
        uint32_t  Generation = 0;
        SlotState State      = SlotState::Free;
    };

    // Grows the metadata vector if needed to accommodate index 'needed - 1'.
    void GrowMeta_(uint32_t needed) {
        if (needed > m_Meta.size())
            m_Meta.resize(needed);
    }

    // Finds the first free block large enough for 'count' slots and returns the start index.
    // If no block is large enough and growth is allowed, grows the pool.
    // Returns INVALID_ID if allocation fails.
    uint32_t Allocate_(uint32_t count) {
        for (auto it = m_FreeList.begin(); it != m_FreeList.end(); ++it)
        {
            if (it->Count >= count)
            {
                uint32_t start = it->Start;
                it->Count -= count;
                it->Start += count;
                if (it->Count == 0)
                    m_FreeList.erase(it);
                return start;
            }
        }

        if (!m_AllowGrowth)
            return INVALID_ID;

        // Grow by 1.5x or enough to fit the requested count, whichever is larger
        uint32_t newCapacity = std::max(
            (uint32_t)(m_Capacity * 1.5f),
            m_Capacity + count
        );

        uint32_t start = m_Capacity;
        uint32_t added = newCapacity - m_Capacity;

        m_Data.resize(newCapacity);

        // Add any leftover slots beyond the requested count back to the free list
        if (added > count) {
            InsertFreeBlock_(start + count, added - count);
            MergeFreeBlocks_();
        }

        m_Capacity = newCapacity;
        return start;
    }

    // Releases 'count' slots starting at 'start' to the free list.
    // Inserts in sorted order and merges adjacent free blocks automatically.
    // Increments the generation of each freed slot to invalidate stale handles.
    void Free_(uint32_t start, uint32_t count) {
        for (uint32_t i = start; i < start + count; i++) {
            m_Meta[i].State     = SlotState::Free;
            m_Meta[i].RefCount  = 0;
            m_Meta[i].Generation++;
        }

        InsertFreeBlock_(start, count);
        // Merge adjacent free blocks to reduce fragmentation
        MergeFreeBlocks_();
    }


    // Inserts a block into the free list in sorted order by Start
    void InsertFreeBlock_(uint32_t start, uint32_t count) {
        auto it = std::lower_bound(m_FreeList.begin(), m_FreeList.end(),
            PoolSpan<T>{ start, count },
            [](const PoolSpan<T>& a, const PoolSpan<T>& b) { return a.Start < b.Start; });
        m_FreeList.insert(it, { start, count });
    }

    // Merges all adjacent free blocks to reduce fragmentation
    void MergeFreeBlocks_() {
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



    std::vector<T>             m_Data;      // underlying data storage
    std::vector<SlotMeta>      m_Meta;      // per-slot metadata, grows as slots are used
    std::vector<PoolSpan<T>>   m_FreeList;  // sorted list of free contiguous blocks
    uint32_t                   m_Capacity;
    bool                       m_AllowGrowth;
};

} // namespace SF
