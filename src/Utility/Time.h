#pragma once

class Time {
	
	void CalculateDt();

	static float deltaTime;
};

float Time::deltaTime = 0.f;