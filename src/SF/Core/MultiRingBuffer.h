#pragma once
#include <vector>
#include <array>
#include <queue>
#include <atomic>
#include <cstdint>
#include <algorithm>
#include "SF/Core/RingBuffer.h"

namespace SF {

template<typename CommandType, uint32_t MaxChannels = 16, size_t ChannelCapacity = 1024>
class MultiRingBuffer
{
public:

    // -----------------------------------------------------------------------
    // TimestampedCommand — wraps a command with a globally unique timestamp
    // for ordering across channels during drain
    // -----------------------------------------------------------------------
    struct TimestampedCommand
    {
        uint64_t    Timestamp;
        CommandType Command;

        bool operator>(const TimestampedCommand& other) const
        {
            return Timestamp > other.Timestamp;
        }
    };

    // -----------------------------------------------------------------------
    // Construction — initialise with fixed number of channels
    // Each thread gets one channel, identified by its channel ID
    // -----------------------------------------------------------------------
    explicit MultiRingBuffer(uint32_t channelCount)
        : m_ChannelCount(channelCount)
    {}

    // -----------------------------------------------------------------------
    // Push — called from any thread using its assigned channel ID
    // Stamps command with a globally unique timestamp and pushes to channel
    // -----------------------------------------------------------------------
    void Push(uint32_t channelID, CommandType cmd)
    {
        TimestampedCommand tcmd{
            m_GlobalTimestamp.fetch_add(1, std::memory_order_relaxed),
            std::move(cmd)
        };

        // Stall if channel is full
        while (!m_Channels[channelID].Queue.push(tcmd))
            std::this_thread::yield();
    }

    // -----------------------------------------------------------------------
    // Drain — called from owning thread only
    // Pops all commands from all channels, merges in timestamp order
    // using a min-heap k-way merge
    // -----------------------------------------------------------------------
    std::vector<TimestampedCommand> Drain()
    {
        // --- Collect all commands from all channels into temporary buffers ---
        // We pop everything first so Push can continue writing immediately
        std::array<std::vector<TimestampedCommand>, MaxChannels> buffers;
        TimestampedCommand cmd;
        for (uint32_t i = 0; i < m_ChannelCount; i++)
            while (m_Channels[i].Queue.pop(cmd))
                buffers[i].push_back(std::move(cmd));

        // --- Seed the min-heap ---
        // Push the first element of each channel's buffer into the heap.
        // Heap stores (timestamp, channelIndex).
        // Min-heap always surfaces the lowest timestamp at top().
        using Entry = std::pair<uint64_t, uint32_t>;
        std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> heap;

        for (uint32_t i = 0; i < m_ChannelCount; i++)
            if (!buffers[i].empty())
                heap.push({ buffers[i].front().Timestamp, i });

        // --- K-way merge ---
        // positions[i] tracks how far we've consumed channel i's buffer.
        // Each iteration:
        //   1. top() gives the channel with the lowest timestamp
        //   2. We move that command into result
        //   3. We advance that channel's position
        //   4. We push the next command from that channel into the heap
        // The heap always contains at most one candidate per channel.
        std::array<uint32_t, MaxChannels> positions{};
        std::vector<TimestampedCommand> result;

        while (!heap.empty())
        {
            // Read lowest timestamp and which channel it came from
            auto [timestamp, channelIdx] = heap.top();
            heap.pop();

            // Move that command into result and advance this channel's position
            result.push_back(std::move(buffers[channelIdx][positions[channelIdx]++]));

            // If this channel has more commands, push next one into heap
            if (positions[channelIdx] < buffers[channelIdx].size())
                heap.push({ buffers[channelIdx][positions[channelIdx]].Timestamp, channelIdx });
        }

        return result;
    }

private:

    // -----------------------------------------------------------------------
    // Channel — one per thread, owns a SPSC ring buffer
    // Thread writes via Push, owning thread reads via Drain
    // -----------------------------------------------------------------------
    struct Channel
    {
        RingBuffer<TimestampedCommand, ChannelCapacity> Queue;
    };

    // -----------------------------------------------------------------------
    // Data
    // -----------------------------------------------------------------------
    std::array<Channel, MaxChannels> m_Channels;
    uint32_t                         m_ChannelCount;
    std::atomic<uint64_t>            m_GlobalTimestamp { 0 };
};

} // namespace SF
