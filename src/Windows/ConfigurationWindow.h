#pragma once

#include "imgui.h"
#include "implot.h"
#include "WindowsManager.h"
#include "HardwareInfo.h"
#include "config.h"
#include <vector>

class ConfigurationWindow : public WindowsManager
{
public:
	ConfigurationWindow();
	void DrawWindow() override;

private:
	void drawApplicationTab();
	void drawWindowTab();
	void drawHardwareTab();
	

	void drawHardwareSpec(const char* label, const char* value, bool wrap = false);

	HardwareInfo getHardwareInfo();

	// Color for drawing the hardware specs values.
	const ImVec4 specsColor = ImVec4(1.0f, 0.85f, 0.3f, 1.0f);
	std::vector<int> framesVector;
	
};