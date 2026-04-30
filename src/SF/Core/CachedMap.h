#pragma once
#include <cstdint>
#include <unordered_map>

namespace SF {
// CachedMap -- a cache-fronted unordered_map for fast repeated lookups
// CacheSize must be a power of 2 -- enforced by static_assert
// This allows replacing expensive modulo with a fast bitwise AND
//
// On hit:  entry is swapped to Head -- most recently used is always at Head
// On miss: backing unordered_map is consulted, result cached at Head
// Eviction: Head moves back by 1, overwriting the oldest entry
//
// EmptyKey is the sentinel value for empty cache slots
// Must be a value that can never be a valid key
template<typename Key, typename Value, uint32_t CacheSize = 16, Key EmptyKey = Key{}>
struct CachedMap
{
    static constexpr uint32_t CACHE_SIZE = CacheSize;

    // CACHE_MASK = CACHE_SIZE - 1, used to replace modulo with AND
    // e.g. x % 16 == x & 15 when 16 is a power of 2
    static constexpr uint32_t CACHE_MASK = CACHE_SIZE - 1;

    static_assert((CACHE_SIZE & CACHE_MASK) == 0, "CacheSize must be a power of 2");

    struct CacheEntry {
        Key   K = EmptyKey;
        Value V = {};
    };

    // Cache -- circular buffer, Head points to most recently used entry
    // Entries age away from Head -- least recently used is just behind Head
    CacheEntry                     Cache[CACHE_SIZE];
    uint32_t                       Head = 0;

    // Backing map -- full key -> value mapping
    // Only consulted on cache miss -- after warmup this rarely happens
    std::unordered_map<Key, Value> Map;

    CachedMap()
    {
        for (auto& e : Cache) e.K = EmptyKey;
        Head = 0;
    }

    // Returns the value for key, inserting a default Value{} if not found
    // Search starts at Head and wraps around via AND with CACHE_MASK
    // On hit, entry is swapped to Head so next search finds it in 1 iteration
    // On miss, Head moves back 1 -- unsigned underflow wraps to UINT32_MAX,
    // AND with CACHE_MASK gives correct wraparound e.g. (0 - 1) & 15 == 15
    Value GetOrAdd(const Key& key)
    {
        for (uint32_t n = 0; n < CACHE_SIZE; n++)
        {
            uint32_t i = (Head + n) & CACHE_MASK;
            if (Cache[i].K == key)
            {
                std::swap(Cache[i], Cache[Head]);
                return Cache[Head].V;
            }
        }

        auto it = Map.find(key);
        if (it == Map.end())
        {
            Map[key] = Value{};
            it       = Map.find(key);
        }

        // Unsigned underflow: (0 - 1) wraps to UINT32_MAX, AND with CACHE_MASK gives CACHE_SIZE - 1
        Head        = (Head - 1) & CACHE_MASK;
        Cache[Head] = { key, it->second };

        return it->second;
    }

    // Insert or update a key-value pair in both cache and backing map
    void Set(const Key& key, const Value& value)
    {
        Map[key] = value;

        // Update cache entry if present, swap to Head
        for (uint32_t n = 0; n < CACHE_SIZE; n++)
        {
            uint32_t i = (Head + n) & CACHE_MASK;
            if (Cache[i].K == key)
            {
                Cache[i].V = value;
                std::swap(Cache[i], Cache[Head]);
                return;
            }
        }

        // Not in cache -- insert at Head, evicting oldest entry
        Head        = (Head - 1) & CACHE_MASK;
        Cache[Head] = { key, value };
    }

    // Returns pointer to value if found, nullptr if not
    Value* Find(const Key& key)
    {
        for (uint32_t n = 0; n < CACHE_SIZE; n++)
        {
            uint32_t i = (Head + n) & CACHE_MASK;
            if (Cache[i].K == key)
            {
                std::swap(Cache[i], Cache[Head]);
                return &Cache[Head].V;
            }
        }

        auto it = Map.find(key);
        if (it == Map.end()) return nullptr;

        Head        = (Head - 1) & CACHE_MASK;
        Cache[Head] = { key, it->second };
        return &Cache[Head].V;
    }

    // Clears both cache and backing map
    void Clear()
    {
        Map.clear();
        for (auto& e : Cache) e.K = EmptyKey;
        Head = 0;
    }

    uint32_t Size() const { return (uint32_t)Map.size(); }
};

} // namespace SF
