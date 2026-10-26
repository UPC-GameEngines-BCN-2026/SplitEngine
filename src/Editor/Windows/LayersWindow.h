#pragma once
#include "WindowsManager.h"

class LayersWindow : public WindowsManager
{
public:
	LayersWindow();

	void DrawWindow() override;
};