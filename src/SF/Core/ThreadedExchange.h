#pragma once
#include <atomic>
#include <bit>
#include <cstdint>

namespace SF {


template<typename T>
struct ThreadedIndexExchange {
    static_assert(
        std::is_same_v<T, uint8_t>  ||
        std::is_same_v<T, uint16_t> ||
        std::is_same_v<T, uint32_t> ||
        std::is_same_v<T, uint64_t>,
        "ThreadedIndexExchange only supports uint8_t, uint16_t, uint32_t, uint64_t");

    static constexpr T NewFlag   = T(1) << (sizeof(T) * 8 - 1);
    static constexpr T IndexMask = ~NewFlag;

    explicit ThreadedIndexExchange(T initialIndex = 0) {
        State.store(initialIndex, std::memory_order_relaxed);
    }

    bool HasNew() const {
        return State.load(std::memory_order_acquire) & NewFlag;
    }

    void Swap(T& index, bool bNew) {
        T desired = index | (bNew ? NewFlag : T(0));
        T prev = State.exchange(desired, std::memory_order_acq_rel);
        index = prev & IndexMask;
    }

    std::atomic<T> State;
};




template<typename TData>
struct ThreadedSlotExchange {
    TData                          Slots[3];
    ThreadedIndexExchange<uint8_t> Exchange{ 1 };
    uint8_t                        ProducerIndex{ 0 };
    uint8_t                        ConsumerIndex{ 2 };

    TData* GetProducer() { return &Slots[ProducerIndex]; }
    void   Publish()     { Exchange.Swap(ProducerIndex, true); }

    TData* GetConsumer() { return &Slots[ConsumerIndex]; }
    bool   Consume()     {
        if (!Exchange.HasNew()) return false;
        Exchange.Swap(ConsumerIndex, false);
        return true;
    }
};

} // namespace SF
