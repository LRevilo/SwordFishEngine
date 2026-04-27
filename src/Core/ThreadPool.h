// ThreadPool.h
#pragma once
#include <thread>
#include <semaphore>
#include <vector>
#include <cstdint>

struct WorkerThread
{
    std::binary_semaphore  Start { 0 };
    std::binary_semaphore  Done  { 0 };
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
                while (true) {
                    w->Start.acquire();
                    if (!w->Task) return;
                    w->Task();
                    w->Task = nullptr;
                    w->Done.release();
                }
            });
        }
    }

    void Submit(uint32_t workerIndex, std::function<void()> task)
    {
        Workers[workerIndex]->Task = std::move(task);
        Workers[workerIndex]->Start.release();
        ActiveCount++;
    }

    void WaitAll()
    {
        for (uint32_t i = 0; i < ActiveCount; i++)
            Workers[i]->Done.acquire();
        ActiveCount = 0;
    }

    void Destroy()
    {
        for (auto& worker : Workers)
        {
            worker->Task = nullptr;
            worker->Start.release();
        }
        for (auto& worker : Workers)
            worker->Thread.join();
    }

    uint32_t ThreadCount() const { return (uint32_t)Workers.size(); }
};