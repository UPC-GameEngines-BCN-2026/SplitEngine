#pragma once

#include "WindowsManager.h"

#include "imgui.h"
#include <SDL3/SDL.h>

class GameWindow : public WindowsManager
{
public:
	GameWindow();
	void DrawWindow() override;
};