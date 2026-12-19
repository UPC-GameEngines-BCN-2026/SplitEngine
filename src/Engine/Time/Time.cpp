#include "Time.h"
#include <SDL3/SDL_timer.h>
#include <vector>
#include <algorithm>
#include <PrintLog/Log.h>

namespace Engine
{
	static void PushLog(std::vector<float>& vector, float value)
	{
		if (vector.size() >= Time::LOG_SIZE) vector.erase(vector.begin());
		vector.push_back(value);
	}

	void Time::Init()
	{
		lastCounter = SDL_GetPerformanceCounter();
		deltaTime = unscaledDeltaTime = 0.0f;
		time = unscaledTime = 0.0f;
		timeScale = 1.0f;
		paused = true;
		stepRequested = false;
		frameCount = 0;
	}

	void Time::BeginFrame()
	{
		frameStart = SDL_GetPerformanceCounter();
		Uint64 frequency = SDL_GetPerformanceFrequency();

		float raw = (static_cast<float>(frameStart) - lastCounter) / frequency;
		lastCounter = frameStart;

		unscaledDeltaTime = std::min(raw, maxDeltaTime);
		unscaledTime += unscaledDeltaTime;

		if (!paused) deltaTime = unscaledDeltaTime * timeScale;
		else if (stepRequested) deltaTime = stepDelta;
		else deltaTime = 0.0f;

		stepRequested = false;

		time += deltaTime;
		frameCount++;
	}

	void Time::EndFrame()
	{
		Uint64 frequency = SDL_GetPerformanceFrequency();

		if (targetFrameRate > 0)
		{
			const double targetMs = static_cast<double>(1000) / targetFrameRate;
			const double elapsedMs = (SDL_GetPerformanceCounter() - static_cast<double>(frameStart)) * 1000 / frequency;

			if (elapsedMs < targetMs) SDL_DelayPrecise((targetMs - elapsedMs) * 1000000);
		}

		float frameMs = (SDL_GetPerformanceCounter() - frameStart) * 1000.0f / frequency;
		fps = (int)frameMs > 0.0f ? 1000.0f / frameMs : 0.0f; // Delta time is now in seconds
		stepDelta = 1.0f / fps;

		PushLog(fps_log, fps);
		PushLog(ms_log, frameMs);
	}

	void Time::SetTimeScale(float scale) { timeScale = std::clamp(scale, 0.0f, 100.0f); }
}