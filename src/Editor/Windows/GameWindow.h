#pragma once

#include "WindowsManager.h"

#include "imgui.h"
#include <SDL3/SDL.h>
#include <FrameBufferObject.h>
#include <Scene/Scene.h>
#include <Components/CameraComponent.h>

namespace Editor
{
	using namespace Engine;

	class GameWindow : public WindowsManager
	{
	public:
		GameWindow();

		void DrawWindow() override;

		void BeginRender();
		void EndRender();

		Matrix4x4 GetView() const;
		Matrix4x4 GetProjection() const;

		bool HasCamera() const { return mainCamera && mainCamera->active && mainCamera->GetGameObject() && mainCamera->GetGameObject()->active; }
		std::shared_ptr<CameraComponent> GetMainCamera() const { return mainCamera; }
		void UpdateCamera();

	private:
		void DrawGameMenuBar();

	private:
		std::shared_ptr<CameraComponent> mainCamera;

	private:

		FrameBufferObject fbo;

		Vector2 gameWindowSize = { 1920, 1080 };
		Vector2 previousGameWindowSize = { 1920, 1080 };
		bool shouldRefresh = false;
		float ratio = 1.0f;
		float ratioX = 1.0f;
		float ratioY = 1.0f;
		float ratioWindow = 1.0f;
		float verticalMarginWindow = 0.0f;
		float horizontalMarginWindow = 0.0f;
		bool showGizmos = false;
	};
}