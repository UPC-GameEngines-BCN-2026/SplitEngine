#pragma once

#include "imgui.h"

class ConfigurationWindow {
public:
	void draw();

private:
	void drawApplicationTab();
	void drawWindowTab();
	void drawHardwareTab();
};