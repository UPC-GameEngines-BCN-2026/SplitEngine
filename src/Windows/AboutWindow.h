#pragma once
#include "WindowsManager.h"

class AboutWindow : WindowsManager
{
public:
	AboutWindow();
	void DrawWindow() override;
	bool showWindow = true;
};