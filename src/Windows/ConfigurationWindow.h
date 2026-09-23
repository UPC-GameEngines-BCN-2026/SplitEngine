#pragma once

#include "imgui.h"
#include "WindowsManager.h"

class ConfigurationWindow : public WindowsManager
{
public:
	ConfigurationWindow();
	void DrawWindow() override;

private:
	void drawApplicationTab();
	void drawWindowTab();
	void drawHardwareTab();
};