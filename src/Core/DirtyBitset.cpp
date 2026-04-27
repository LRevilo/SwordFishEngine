// DirtyBitset.cpp
#include "DirtyBitset.h"
#include <immintrin.h>

inline uint32_t CountTrailingZeros(uint64_t word)
{
#if defined(_MSC_VER)
    unsigned long bit;
    _BitScanForward64(&bit, word);
    return bit;
#else
    return __builtin_ctzll(word);
#endif
}


DirtyBitset::DirtyBitset(uint32_t capacity)
{  
    // pad words to be multiple of 4
    uint32_t words = (capacity + 63) / 64;
    if (words % 4 != 0)
        words += 4 - (words % 4);
    WordCount = words;
    Words.assign(WordCount, 0);
}

void DirtyBitset::ClearAll()
{
    memset(Words.data(), 0, Words.size() * sizeof(uint64_t));
}

void DirtyBitset::CollectAll(std::vector<uint32_t>& outDirty) const
{   
    // simd to check  256 bits at once
    // if any bit in the 256 bit chunk is '1'
    for (uint32_t w = 0; w < WordCount; w += 4)
    {
        __m256i chunk = _mm256_loadu_si256((__m256i*)&Words[w]);
        if (_mm256_testz_si256(chunk, chunk)) continue;

        // if any bit in the 256 chunk is 1, find it
        // convert its 'position' in the bitset to an index, 
        // and add it to the outDirty list
        
        for (uint32_t i = w; i < w + 4 && i < WordCount; i++)
        {
            uint64_t word = Words[i];
            while (word)
            {   
                // count trailing zeros, gives the position of the lowest set bit
                uint32_t bit = CountTrailingZeros(word);
                // convert to actual index, 
                // i * 64 is the base index for this word, bit is the offset within it
                outDirty.push_back(i * 64 + bit);

                // clears the lowest set bit. e.g. 0b1010 & 0b1001 = 0b1000, 
                // so next iteration finds the next set bit
                word &= word - 1;
            }
        }
    }
}