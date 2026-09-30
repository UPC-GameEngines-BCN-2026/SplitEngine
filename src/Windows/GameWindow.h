#pragma once

#include "WindowsManager.h"

#include "imgui.h"
#include <SDL3/SDL.h>
#include <CameraComponent.h>
#include <FrameBufferObject.h>

class GameWindow : public WindowsManager
{
public:
	GameWindow();
	void DrawWindow() override;

private:
	CameraComponent* mainCamera;
	ImVec2 gameWindowSize;
	FrameBufferObject fbo;
};