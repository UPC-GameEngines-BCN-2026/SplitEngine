#pragma once
#include <vector>

namespace {
	int targetFrameRate = 60;
	std::vector<float> fps_log(25, 30);
	std::vector<float> ms_log(25, 30);
	float dt;
	int currentFPS;
}