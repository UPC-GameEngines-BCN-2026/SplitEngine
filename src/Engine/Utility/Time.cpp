#include "Time.h"
#include <SDL3/SDL_timer.h>
#include <vector>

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
	frameCount = 0;
}

void Time::BeginFrame()
{
	frameStart = SDL_GetPerformanceCounter();
	Uint64 frequency = SDL_GetPerformanceFrequency();

	float raw = (static_cast<float>(frameStart) - lastCounter) / frequency;
	lastCounter = frameStart;

	unscaledDeltaTime = std::min(raw, maxDeltaTime);
	deltaTime = unscaledDeltaTime * timeScale;

	unscaledTime += unscaledDeltaTime;
	time += deltaTime;
	frameCount++;
}

void Time::EndFrame()
{
	Uint64 frequency = SDL_GetPerformanceFrequency();

	if (targetFrameRate > 0)
	{
		double targetMs = static_cast<double>(1000) / targetFrameRate;
		double elapsedMs = (SDL_GetPerformanceCounter() - static_cast<double>(frameStart)) * 1000 / frequency;

		if (elapsedMs < targetMs) SDL_DelayPrecise((targetMs - elapsedMs) * 1000000);
	}

	float frameMs = (SDL_GetPerformanceCounter() - frameStart) * 1000.0f / frequency;
	fps = (int)frameMs > 0.0f ? 1000.0f / frameMs : 0.0f; // Delta time is now in seconds

	PushLog(fps_log, fps);
	PushLog(ms_log, frameMs);
}