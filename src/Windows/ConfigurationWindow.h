#pragma once

#include "imgui.h"
#include "implot.h"
#include "WindowsManager.h"
#include "HardwareInfo.h"
#include "InputInfo.h"

class ConfigurationWindow : public WindowsManager
{
public:
	ConfigurationWindow();
	void DrawWindow() override;

private:
	void drawApplicationTab();
	void drawWindowTab();
	void drawHardwareTab();
	void drawInputTab();

	void drawSpec(const char* label, const char* value, bool wrap = false);

	HardwareInfo getHardwareInfo();
	InputInfo getInputInfo();

	// Color for drawing the hardware specs values.
	const ImVec4 specsColor = ImVec4(1.0f, 0.85f, 0.3f, 1.0f);
};