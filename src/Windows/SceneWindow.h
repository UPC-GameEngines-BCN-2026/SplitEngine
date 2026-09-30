#pragma once

#include "WindowsManager.h"
#include "Camera/SceneCameraContoller.h"

#include "imgui.h"
#include <SDL3/SDL.h>

class SceneWindow : public WindowsManager
{
public:
	SceneWindow();
	void DrawWindow() override;

private:
	glm::mat4 viewMatrix;
	glm::mat4 projectionMatrix;

public:
	SceneCameraController sceneCamera;
};