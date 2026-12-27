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
		bool showGizmos = false;
	};
}