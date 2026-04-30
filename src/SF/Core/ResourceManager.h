#pragma once
#include <vector>
#include <cstdint>
#include <iostream>
#include <thread>
#include "SF/Core/RingBuffer.h"

namespace SF {

template<typename CommandType, typename ResourceType, size_t BufferSize = 128>
class ResourceManager {
public:  

    struct CommandPacket {
        uint64_t SyncID;
        std::vector<CommandType> Commands;
    };    

    ResourceManager() = default;

    // Thread A: Acquire valid index
    size_t AcquireIndex() {
        if (!FreeSlots.empty()) {
            size_t idx = FreeSlots.back();
            FreeSlots.pop_back();
            return idx;
        }
        return TotalCount++;
    }
    // Thread A: Get recycled ids
    void PopRecycles() {
        std::vector<size_t> Batch;
        while (RecycleBuffer.pop(Batch)) {
            for (size_t idx : Batch) { FreeSlots.push_back(idx); }
        }
    }
    // Thread A: Queue a command
    void AddCommand(CommandType cmd) { PendingCommands.push_back(std::move(cmd)); }

    // Thread A: Commit commands to Thread B
    void CommitCommands(uint64_t _SyncID = 0) {
        if (PendingCommands.empty()) return;

        CommandPacket Packet;
        Packet.SyncID = _SyncID;
        Packet.Commands = std::move(PendingCommands);

        if (!CommandBuffer.push(std::move(Packet))) {
            std::cout << "Resource Command Buffer is FULL. Thread stalling." << std::endl;
            while (!CommandBuffer.push(std::move(Packet))) {
                std::this_thread::yield();
            }
        }
        PendingCommands.clear();
    }





    // Thread B: Peek at the next packet without consuming
    const CommandPacket* PeekCommandPacket() {
        return CommandBuffer.peek();
    }

    // Thread B: Retrieve commands
    bool GetNextCommandPacket(CommandPacket& OutPacket) { return CommandBuffer.pop(OutPacket); }


 
    // Thread B: Add a deferred command packet
    void AddDeferredPacket(CommandPacket packet) {
        DeferredCommands.push_back(std::move(packet));
    }
    // Thread B: Return and remove all deferred packets with SyncID <= syncID
    std::vector<CommandPacket> FlushDeferred(uint64_t syncID) {
        std::vector<CommandPacket> ready;
        auto it = DeferredCommands.begin();
        while (it != DeferredCommands.end()) {
            if (it->SyncID <= syncID) {
                ready.push_back(std::move(*it));
                it = DeferredCommands.erase(it);
            } else {
                ++it;
            }
        }
        return ready;
    }

    // Thread B: Recycle an index
    void AddRecycle(size_t Index) { PendingRecycles.push_back(Index); }

    // Thread B: Commit recycles to Thread A
    void CommitRecycles() {
        if (PendingRecycles.empty()) return;
        if (!RecycleBuffer.push(std::move(PendingRecycles))) {
            std::cout << "Resource Recycle Buffer is FULL. Thread stalling." << std::endl;
            while (!RecycleBuffer.push(std::move(PendingRecycles))) {
                std::this_thread::yield();
            }
        }
        PendingRecycles.clear();
    }


    // Thread B: Get size
    size_t Size() const {
        return Resources.size();
    }

    // Thread B: Resource Access
    ResourceType& Get(size_t Index) {
        return Resources[Index];
    }

    // Thread B: Resource Update with Bounds Safety
    void Set(size_t Index, ResourceType&& Resource) {
        if (Index >= Resources.size()) {
            Resources.resize(Index + 1);
        }
        Resources[Index] = std::move(Resource);
    }

    // Thread B: Validation check
    bool Exists(size_t Index) const {
        return Index < Resources.size();
    }

    // Iteration Support for Thread B
    auto begin() { return Resources.begin(); }
    auto end() { return Resources.end(); }
    auto begin() const { return Resources.begin(); }
    auto end() const { return Resources.end(); }   


private:
    // Thread B: Data storage
    std::vector<ResourceType> Resources;

    std::vector<CommandType> PendingCommands;
    RingBuffer<CommandPacket, BufferSize> CommandBuffer;

    std::vector<CommandPacket> DeferredCommands;

    std::vector<size_t> FreeSlots;
    size_t TotalCount = 0;

    std::vector<size_t> PendingRecycles;
    RingBuffer<std::vector<size_t>, BufferSize> RecycleBuffer;
};

} // namespace SF
