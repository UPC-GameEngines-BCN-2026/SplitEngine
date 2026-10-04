#pragma once
#include "WindowsManager.h"

class TagsWindow : public WindowsManager
{
public:
	TagsWindow();

	void DrawWindow() override;
};