#pragma once

#include "imgui.h"
#include "implot.h"
#include "WindowsManager.h"
#include "HardwareInfo.h"
#include "config.h"
#include <vector>
#include "Input/InputInfo.h"
#include <SDL3/SDL.h>

namespace Editor
{
	using namespace Engine;

	class ConfigurationWindow : public WindowsManager
	{
	public:
		ConfigurationWindow();
		void DrawWindow() override;
		void SetWindow(SDL_Window* w) { window = w; }
		float GetBrightness() const override { return brightness; }

	private:
		void drawApplicationTab();
		void drawWindowTab();
		void drawHardwareTab();
		void drawInputTab();

		void drawSpec(const char* label, const char* value, bool wrap = false);

		HardwareInfo getHardwareInfo();
		InputInfo getInputInfo();

	private:
		SDL_Window* window = nullptr;

		bool windowActive = true;

		int selectedIcon = 0;

		float brightness = 1.0f;

		int width = 1280;
		int height = 1024;

		int size[2] = { 0, 0 };
		int lastWidth = 0;
		int lastHeight = 0;

		int refreshRate = 0;

		bool fullscreen = false;
		bool resizable = false;
		bool borderless = false;

		// Color for drawing the hardware specs values.
		const ImVec4 specsColor = ImVec4(1.0f, 0.85f, 0.3f, 1.0f);

	};
}