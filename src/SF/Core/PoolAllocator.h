#pragma once
#include "SF/Core/PoolSpan.h"
#include <cstdint>
#include <vector>

namespace SF {

class PoolAllocator
{
public:


    PoolAllocator(uint32_t capacity) : m_Capacity(capacity)
    {
        m_FreeList.push_back({ 0, capacity });
    }

    PoolSpan<uint32_t> Allocate(uint32_t count = 1)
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
        return {};
    }

    void Free(PoolSpan<uint32_t> span)
    {
        auto it = std::lower_bound(m_FreeList.begin(), m_FreeList.end(),
            span, [](const PoolSpan<uint32_t>& a, const PoolSpan<uint32_t>& b) { return a.Start < b.Start; });
        m_FreeList.insert(it, { span.Start, span.Count });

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

    uint32_t Capacity() const {return m_Capacity;}
private:
    uint32_t                        m_Capacity;
    std::vector<PoolSpan<uint32_t>> m_FreeList;
};

} // namespace SF
