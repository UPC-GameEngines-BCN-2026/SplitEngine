#pragma once

#include "WindowsManager.h"

#include "imgui.h"
#include <SDL3/SDL.h>
#include <FrameBufferObject.h>
#include <Scene/Scene.h>

class GameWindow : public WindowsManager
{
public:
	GameWindow();

	void DrawWindow() override;

	void Render();

private:
	ImVec2 gameWindowSize = { 1920,1080 };
	bool shouldRefresh = true;
	bool hasCamera = false;
	FrameBufferObject fbo;
	std::shared_ptr<Scene> scene;
};