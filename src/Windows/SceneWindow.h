#pragma once

#include "WindowsManager.h"
#include "Camera/SceneCameraContoller.h"
#include "GameObject/GameObject.h"
#include "Utility/SelectionManager.h"

#include "glad/glad.h"
#include "imgui.h"
#include <glm/glm.hpp>
#include <SDL3/SDL.h>
#include <FrameBufferObject.h>
#include "Math/Matrix4x4.h"
#include "Math/Vector3.h"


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

	bool IsInsideWindow(Vector2 pos) override;

	const Matrix4x4& GetView() const { return viewMatrix; }
	const Matrix4x4& GetProjection() const { return projectionMatrix; }

private:
	//void CreateFBO(int width, int height);

	FrameBufferObject fbo;

	Matrix4x4 viewMatrix		= Matrix4x4::identity;
	Matrix4x4 projectionMatrix	= Matrix4x4::identity;
	Matrix4x4 modelMatrix		= Matrix4x4::identity;

	ImVec2 sceneWindowSize = { 1920, 1080 };
	bool shouldRefresh = false;

	Vector3 rot;

	bool hovered = false;

	ImVec2 position;
	ImVec2 size;

public:
	SceneCameraController sceneCamera;
	int gizmoType = -1;
	int mode = -1;
};