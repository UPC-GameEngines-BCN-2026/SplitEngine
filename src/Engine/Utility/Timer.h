#pragma once
#include <sdl3/SDL_timer.h>

namespace Engine
{
	class Timer
	{
	public:

		// Constructor
		Timer();

		void Start();
		Uint64 ReadSec() const;
		Uint64 ReadMSec() const;

	private:
		Uint64 startTime;
	};
}