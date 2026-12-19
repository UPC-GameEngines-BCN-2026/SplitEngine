#include "Timer.h"

namespace Engine
{
	Timer::Timer()
	{
		Start();
	}

	void Timer::Start()
	{
		startTime = SDL_GetTicks();
	}

	Uint64 Timer::ReadSec() const
	{
		return (SDL_GetTicks() - startTime) / 1000;
	}

	Uint64 Timer::ReadMSec() const
	{
		return SDL_GetTicks() - startTime;
	}
}