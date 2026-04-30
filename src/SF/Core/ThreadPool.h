// ThreadPool.h
#pragma once
#include <thread>
#include <atomic>
#include <vector>
#include <functional>
#include <cstdint>

namespace SF {

struct WorkerThread
{
    std::atomic<bool>      HasWork { false };
    std::atomic<bool>      IsDone  { true  };
    std::atomic<bool>      Running { true  };
    std::thread            Thread;
    std::function<void()>  Task;
};

struct ThreadPool
{
    std::vector<std::unique_ptr<WorkerThread>> Workers;
    uint32_t ActiveCount = 0;   

    void Init(uint32_t threadCount)
    {
        Workers.resize(threadCount);
        for (auto& worker : Workers)
        {
            worker = std::make_unique<WorkerThread>();
            worker->Thread = std::thread([w = worker.get()] {
                while (w->Running.load(std::memory_order_relaxed))
                {
                    // spin until work arrives
                    while (!w->HasWork.load(std::memory_order_acquire) && w->Running.load(std::memory_order_relaxed))
                       { _mm_pause();} // hint to CPU we are spinning
                    if (!w->Running.load(std::memory_order_relaxed)) return;
                    w->Task();
                    w->Task     = nullptr;
                    w->HasWork.store(false, std::memory_order_relaxed);
                    w->IsDone.store(true, std::memory_order_release);
                }
            });
        }
    }

    void Submit(uint32_t workerIndex, std::function<void()> task)
    {
        auto& worker  = Workers[workerIndex];
        worker->Task  = std::move(task);
        worker->IsDone.store(false, std::memory_order_relaxed);
        worker->HasWork.store(true, std::memory_order_release);
        ActiveCount++;
    }

    void WaitAll()
    {
        for (uint32_t i = 0; i < ActiveCount; i++)
            while (!Workers[i]->IsDone.load(std::memory_order_acquire))
                _mm_pause();
        ActiveCount = 0;
    }

    void Destroy()
    {
        for (auto& worker : Workers)
            worker->Running.store(false, std::memory_order_relaxed);
        for (auto& worker : Workers)
            worker->Thread.join();
    }

    uint32_t ThreadCount() const { return (uint32_t)Workers.size(); }
};

} // namespace SF
