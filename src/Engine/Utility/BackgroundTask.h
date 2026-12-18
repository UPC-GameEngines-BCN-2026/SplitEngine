#pragma once
#include <thread>
#include <functional>
#include <atomic>
#include <chrono>
#include <mutex>
#include <condition_variable>

namespace Engine
{
    class BackgroundTask
    {
    public:
        BackgroundTask() = default;

        ~BackgroundTask()
        {
            Stop();
        }

        void Start(std::function<void()> task, int intervalMs = 1000)
        {
            Stop();

            running = true;

            worker = std::thread([this, task = std::move(task), intervalMs]()
                {
                    while (running)
                    {
                        task();
                        std::unique_lock<std::mutex> lock(mutex);
                        cv.wait_for(lock, std::chrono::milliseconds(intervalMs), [this]() { return !running; });
                    }
                });
        }

        void Stop()
        {
            running = false;
            cv.notify_all();

            if (worker.joinable()) worker.join();
        }

        bool IsRunning() const
        {
            return running;
        }

    private:
        std::thread worker;
        std::atomic<bool> running = false;

        std::mutex mutex;
        std::condition_variable cv;
    };
}