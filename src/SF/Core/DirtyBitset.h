// DirtyBitset.h
#pragma once
#include <cstdint>
#include <vector>

namespace SF {

struct DirtyBitset
{
    DirtyBitset(uint32_t capacity);

    void MarkBit(uint32_t id)
    {    
        // id/64 to get which 'word' we are in (64bits per word)
        // then id % 64  to get the 'index' into those 64bits
        // then bitshift 1 by id%64 to get the 'mask' and |=  it
        Words[id >> 6] |= (1ULL << (id & 63));
    }
    void ClearBit(uint32_t id)
    {   
        // same thing, except instead of setting the bit,
        // we clear it
        Words[id >> 6] &= ~(1ULL << (id & 63));
    }  

    uint32_t CountMarkedBits() const;
    
    void MarkBitRange(uint32_t start, uint32_t count);
    void ClearBitRange(uint32_t start, uint32_t count);

    void ClearAll();
    void CollectAll(std::vector<uint32_t>& outDirty) const;  
    
    uint32_t Capacity() const { return WordCount * 64; }
private:
    uint32_t              WordCount;
    std::vector<uint64_t> Words;
};

} // namespace SF
