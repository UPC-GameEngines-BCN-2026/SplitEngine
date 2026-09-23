#pragma once

#include "imgui.h"

class ConfigurationWindow {
public:
	void draw();

private:
	void drawApplicationTab();
	void drawWindowTab();
	void drawHardwareTab();

	const ImVec4 specsColor = ImVec4(1.0f, 0.85f, 0.3f, 1.0f);
};