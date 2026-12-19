#pragma once
#include <functional>
#include <mutex>
#include <deque>

namespace Engine
{
	// Only use Main Thread for things that needs to be loaded in the main thread
	class MainThread
	{
	public:
		static void Enqueue(std::function<void()> task)
		{
			std::lock_guard<std::mutex> lock(mutex);
			tasks.push_back(std::move(task));
		}

		// Always one task is done per frame, but the time is limited to 4ms
		// (is a task needs for example 6 ms, the total time will be that time, but then it will stop 
		// and continue in the next frame)
		static void Process(float budgetMs = 4.0f)
		{
			using Clock = std::chrono::steady_clock;
			const auto start = Clock::now();

			while (true)
			{
				std::function<void()> task;
				{
					std::lock_guard<std::mutex> lock(mutex);
					if (tasks.empty()) return;
					task = std::move(tasks.front());
					tasks.pop_front();
				}

				task();

				if (budgetMs > 0.0f)
				{
					const float elapsed = std::chrono::duration<float, std::milli>(Clock::now() - start).count();
					if (elapsed >= budgetMs) return;
				}
			}
		}

		static void ClearTasks() { tasks.clear(); }

	private:
		static inline std::mutex mutex;
		static inline std::deque<std::function<void()>> tasks;
	};
}