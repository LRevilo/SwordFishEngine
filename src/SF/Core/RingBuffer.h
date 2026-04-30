#pragma once
#include <atomic>
#include <array>
#include <new> 

namespace SF {

// Ring buffer for SPSC, rigtorp's version caches the read and write
// indexs making it faster than my old implementation

// © 2021 Erik Rigtorp <erik@rigtorp.se>
// SPDX-License-Identifier: CC0-1.0


// Use a hardware-specific constant to prevent False Sharing
#if defined(__cpp_lib_hardware_interference_size)
    using std::hardware_destructive_interference_size;
#else
    constexpr size_t hardware_destructive_interference_size = 64;
#endif

template<typename T, size_t capacity>
struct RingBuffer {
public:



    // Align head and tail to different cache lines to prevent False Sharing
    // Otherwise, Thread B and Thread C will fight over the same L1 cache line 

    // cache the read and write index to avoid needing to access the atomic sizes
    // on every push/pull unless needed
    alignas(hardware_destructive_interference_size) std::atomic<size_t> readIdx_{0};
    alignas(hardware_destructive_interference_size) size_t writeIdxCached_{0};
    alignas(hardware_destructive_interference_size) std::atomic<size_t> writeIdx_{0};
    alignas(hardware_destructive_interference_size) size_t readIdxCached_{0};
    std::vector<T> data_{}; 
    size_t capacity_ {0};

    RingBuffer() : data_(capacity) {} 

    // Thread A: Thread-safe Push
    bool push(T val) {
        auto const writeIdx = writeIdx_.load(std::memory_order_relaxed);
        auto nextWriteIdx = writeIdx + 1;
        if (nextWriteIdx == data_.size()) { nextWriteIdx = 0;}
        if (nextWriteIdx == readIdxCached_) {
            readIdxCached_ = readIdx_.load(std::memory_order_acquire);
            if (nextWriteIdx == readIdxCached_) { return false;}
        }
        data_[writeIdx] = std::move(val);
        writeIdx_.store(nextWriteIdx, std::memory_order_release);
        return true;
      }

    // Thread B: Thread-safe Pop
    bool pop(T &val) {
        auto const readIdx = readIdx_.load(std::memory_order_relaxed);
        if (readIdx == writeIdxCached_) {
            writeIdxCached_ = writeIdx_.load(std::memory_order_acquire);
            if (readIdx == writeIdxCached_) { return false; }
        }
        val = std::move(data_[readIdx]);
        auto nextReadIdx = readIdx + 1;
        if (nextReadIdx == data_.size()) { nextReadIdx = 0;}
        readIdx_.store(nextReadIdx, std::memory_order_release);
        return true;
    }

    // Thread B: Thread-safe Peek
    // Returns a pointer to the object at readIdx (the next item to be popped)
    const T* peek() {
        auto const readIdx = readIdx_.load(std::memory_order_relaxed);
        if (readIdx == writeIdxCached_) {
            writeIdxCached_ = writeIdx_.load(std::memory_order_acquire);
            if (readIdx == writeIdxCached_) return nullptr;
        }
        return &data_[readIdx];
    }

};

} // namespace SF
