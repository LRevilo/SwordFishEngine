// DirtyBitset.cpp
#include "SF/Core/DirtyBitset.h"
#include <immintrin.h>

namespace SF {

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

inline uint32_t PopCount(uint64_t word)
{
#if defined(_MSC_VER)
    return (uint32_t)__popcnt64(word);
#else
    return (uint32_t)__builtin_popcountll(word);
#endif
}


uint32_t DirtyBitset::CountMarkedBits() const
{
    uint32_t total = 0;
    for (uint32_t w = 0; w < WordCount; w += 4)
    {
        __m256i chunk = _mm256_loadu_si256((__m256i*)&Words[w]);
        if (_mm256_testz_si256(chunk, chunk)) continue;
        for (uint32_t i = w; i < w + 4 && i < WordCount; i++)
            total += PopCount(Words[i]);
    }
    return total;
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
void DirtyBitset::MarkBitRange(uint32_t start, uint32_t count)
{
    if (count == 0) return;

    uint32_t end        = start + count - 1;
    uint32_t firstWord  = start >> 6;
    uint32_t lastWord   = end   >> 6;

    if (firstWord == lastWord)
    {
        // range fits entirely within a single word
        // build a mask covering just the bits from start to end
        // e.g. start=2, count=3 -> bits 2,3,4 set -> 0b00011100
        uint64_t mask = (~0ULL >> (63 - (end & 63))) & (~0ULL << (start & 63));
        Words[firstWord] |= mask;
        return;
    }

    // first partial word - set all bits from (start % 64) to 63
    // e.g. start=5 -> set bits 5..63 of the first word
    Words[firstWord] |= (~0ULL << (start & 63));

    // middle complete words - every bit dirty
    for (uint32_t w = firstWord + 1; w < lastWord; w++)
        Words[w] = ~0ULL;

    // last partial word - set all bits from 0 to (end % 64)
    // e.g. end lands at bit 3 -> set bits 0..3 of the last word
    Words[lastWord] |= (~0ULL >> (63 - (end & 63)));
}

void DirtyBitset::ClearBitRange(uint32_t start, uint32_t count)
{
    if (count == 0) return;

    uint32_t end       = start + count - 1;
    uint32_t firstWord = start >> 6;
    uint32_t lastWord  = end   >> 6;

    if (firstWord == lastWord)
    {
        // range fits in a single word, clear just those bits
        uint64_t mask = (~0ULL >> (63 - (end & 63))) & (~0ULL << (start & 63));
        Words[firstWord] &= ~mask;
        return;
    }

    // first partial word - clear bits from (start % 64) to 63
    Words[firstWord] &= ~(~0ULL << (start & 63));

    // middle complete words - all clean
    for (uint32_t w = firstWord + 1; w < lastWord; w++)
        Words[w] = 0;

    // last partial word - clear bits from 0 to (end % 64)
    Words[lastWord] &= ~(~0ULL >> (63 - (end & 63)));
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

} // namespace SF
