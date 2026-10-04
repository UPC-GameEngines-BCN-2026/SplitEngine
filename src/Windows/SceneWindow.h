#pragma once

#include "WindowsManager.h"
#include "Camera/SceneCameraContoller.h"
#include "GameObject/GameObject.h"

#include "glad/glad.h"
#include "imgui.h"
#include <glm/glm.hpp>
#include <SDL3/SDL.h>
#include <FrameBufferObject.h>
#include "Vectors/Vector3.h"


//struct FrameBufferObject
//{
//	GLuint FBO_ID = 0;
//	GLuint RENDER_TO_TEXTURE_ID = 0;
//	GLuint RBO_DEPTH_STENCIL_ID = 0;
//};  


enum OPERATION {
	TRANSLATE,
	ROTATE,
	SCALE,
};

enum MODE {
	LOCAL,
	WORLD,
};


class SceneWindow : public WindowsManager
{
public:
	SceneWindow();

	void DrawWindow() override;

	void BeginRender();
	void EndRender();

	const glm::mat4& GetView() const { return viewMatrix; }
	const glm::mat4& GetProjection() const { return projectionMatrix; }

private:
	//void CreateFBO(int width, int height);

	FrameBufferObject fbo;

	glm::mat4 viewMatrix		= { 1.0f };
	glm::mat4 projectionMatrix	= { 1.0f };
	glm::mat4 modelMatrix		= { 1.0f };

	ImVec2 sceneWindowSize = { 1920, 1080 };
	bool shouldRefresh = false;

	Vector3 rot;

public:
	SceneCameraController sceneCamera;

	std::shared_ptr<GameObject> currentObject;
	int gizmoType = -1;
	int mode = -1;
};