#pragma once

#include "WindowsManager.h"
#include  <SDL3/SDL_surface.h>
#include "SceneWindow.h"

#include "imgui.h"

namespace Editor
{
	class GizmoWindow : public WindowsManager
	{
	public:
		GizmoWindow();
		void DrawWindow() override;

	private:
		void SetOperation(OPERATION operation);
		void SetMode(MODE mode);

	private:
		SceneWindow* sceneWindow = nullptr;

		bool isTranslate = true;
		bool isRotate = false;
		bool isScale = false;

		bool isLocal = true;
		bool isWorld = false;
	};
}