#pragma once

#include "WindowsManager.h"
#include  <SDL3/SDL_surface.h>
#include "SceneWindow.h"

#include "imgui.h"

class GizmoWindow : public WindowsManager
{
public:
	GizmoWindow();
	void DrawWindow() override;

private:

private:
	SDL_Window* window = nullptr;

	SceneWindow* sceneWindow;
};