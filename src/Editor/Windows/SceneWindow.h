#pragma once

#include "WindowsManager.h"
#include "Camera/SceneCameraContoller.h"
#include "GameObject/GameObject.h"
#include "Utility/SelectionManager.h"
#include "Scene/SceneManager.h"

#include "glad/glad.h"
#include "imgui.h"
#include "ImGuizmo.h"
#include <glm/glm.hpp>
#include <SDL3/SDL.h>
#include "FrameBufferObject.h"
#include "Math/Matrix4x4.h"
#include "Math/Vector3.h"
#include "Math/Vector4.h"

namespace Editor
{
	using Engine::GameObject;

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
		void SceneMenuBar();

		void BeginRender();
		void EndRender() const;

		void DrawGrid() const;

		bool IsInsideWindow(Engine::Vector2 pos) override;

		const Engine::Matrix4x4& GetView() const { return viewMatrix; }
		const Engine::Matrix4x4& GetProjection() const { return projectionMatrix; }

		void SetOperation(ImGuizmo::OPERATION _operation);
		void SetMode(ImGuizmo::MODE _mode);

		bool IsFrustumCullingEnabled() const { return showFrustum; }

	private:
		std::shared_ptr<GameObject> GetHoveredObject3D();
		std::shared_ptr<GameObject> GetHoveredObject2D();

		void PickingPhase(); //testing
		bool HasSelectedAncestor(const std::shared_ptr<GameObject>& obj, const std::vector<std::shared_ptr<GameObject>>& selection);
		void UpdateTransform(std::shared_ptr<GameObject> obj);
		void UpdateAABB(std::shared_ptr<GameObject> obj);

		void SetDrawMode(Engine::DrawMode drawMode);

	private:
		Engine::FrameBufferObject fbo;

		Engine::Matrix4x4 viewMatrix = Engine::Matrix4x4::identity;
		Engine::Matrix4x4 projectionMatrix = Engine::Matrix4x4::identity;
		Engine::Matrix4x4 modelMatrix = Engine::Matrix4x4::identity;

		Engine::Matrix4x4 delta = Engine::Matrix4x4::identity;

		Engine::Vector2 sceneWindowSize = { 1920, 1080 };
		bool shouldRefresh = false;
		bool isOrbiting = false;
		bool isRotating = false;
		bool isfreeMoving = false;
		bool isFocus = false;

		Engine::Vector3 rot;

		bool hovered = false;

		ImVec2 position;
		ImVec2 size;

		bool textured = true;
		bool texturedWireframe = false;
		bool wireframe = false;
		bool checkers = false;

		bool showLight = true;
		bool showGizmos = true;
		bool showFrustum = true;

		Engine::CameraInput input;

		bool gizmoActive = false;

		std::shared_ptr<GameObject> hoveredObject = nullptr;
		ImVec2 viewportPos = ImVec2(0.0f, 0.0f);

		const float snapValues[3] = { 15.0f, 15.0f, 15.0f };
		bool waitMouseRelease = false;
		bool centerMode = true;
		Engine::Vector3 dragCenter;

	public:
		Engine::SceneCameraController sceneCamera;
		int gizmoType = -1;
		int mode = -1;

		bool showGrid = true;
		GLuint gridVAO = 0;
	};
}