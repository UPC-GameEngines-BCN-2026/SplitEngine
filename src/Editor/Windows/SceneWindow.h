#pragma once

#include "WindowsManager.h"
#include "Camera/SceneCameraContoller.h"
#include "GameObject/GameObject.h"
#include "Utility/SelectionManager.h"
#include "Scene/SceneManager.h"
#include "FrameBufferObject.h"
#include "Math/Matrix4x4.h"
#include "Math/Vector3.h"
#include "Math/Vector4.h"

#include "glad/glad.h"
#include "imgui.h"
#include "ImGuizmo.h"
#include <glm/glm.hpp>
#include <SDL3/SDL.h>

namespace Editor
{
	using namespace Engine;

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

		bool IsInsideWindow(Vector2 pos) override;

		const Matrix4x4& GetView() const { return viewMatrix; }
		const Matrix4x4& GetProjection() const { return projectionMatrix; }

		void SetOperation(ImGuizmo::OPERATION _operation);
		void SetMode(ImGuizmo::MODE _mode);

		bool IsFrustumCullingEnabled() const { return showFrustum; }
		void PickingPhase();
		void SelectMultiple();
		bool HasSelectedAncestor(const std::shared_ptr<GameObject>& obj, const std::vector<std::shared_ptr<GameObject>>& selection);
		void UpdateTransform(std::shared_ptr<GameObject> obj);
		void UpdateAABB(std::shared_ptr<GameObject> obj);

	private:
		std::shared_ptr<GameObject> GetHoveredObject3D();
		std::shared_ptr<GameObject> GetHoveredObject2D();

		void SetDrawMode(DrawMode drawMode);

	private:
		FrameBufferObject fbo;

		Matrix4x4 viewMatrix		= Matrix4x4::identity;
		Matrix4x4 projectionMatrix	= Matrix4x4::identity;
		Matrix4x4 modelMatrix		= Matrix4x4::identity;

		Matrix4x4 delta = Matrix4x4::identity;

		Vector2 sceneWindowSize = { 1920, 1080 };
		bool shouldRefresh = false;
		bool isOrbiting = false;
		bool isRotating = false;
		bool isfreeMoving = false;
		bool isFocus = false;

		Vector3 rot;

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

		CameraInput input;

		bool gizmoActive = false;
		const float snapValuesRotation[3] = { 15.0f, 15.0f, 15.0f };
		const float snapValuesTranslation[3] = { 10.0f, 10.0f, 10.0f };
		const float snapValuesScale[3] = { 1.0f, 1.0f, 1.0f };
		bool waitMouseRelease = false;
		bool singlePicking = true;
		ImVec2 initialPickingPosition;
		ImVec2 endPickingPosition;
		bool centerMode = true;
		Vector3 dragCenter;

		std::shared_ptr<GameObject> hoveredObject = nullptr;
		ImVec2 viewportPos = ImVec2(0.0f, 0.0f);

		const float snapValues[3] = { 15.0f, 15.0f, 15.0f };
		bool waitMouseRelease = false;
		bool centerMode = true;
		Vector3 dragCenter;

	public:
		SceneCameraController sceneCamera;
		int gizmoType = -1;
		int mode = -1;

		bool showGrid = true;
	};
}