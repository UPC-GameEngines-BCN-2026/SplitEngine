#pragma once
#include "WindowsManager.h"

class AboutWindow : public WindowsManager
{
public:
	AboutWindow();

	void DrawWindow() override;
};