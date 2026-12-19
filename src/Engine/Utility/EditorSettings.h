#pragma once

namespace Engine
{
	class EditorSettings {
	public:
		bool editorMode = true;

		int themePreset = 0;
		int themeHue = 0; // 0 - 7
		int themeAlt = 0; // 0 - 7
		int themeNav = 0; // 0 - 7
		bool themeLight = 0;
		bool themeCompact = 0;
		bool themeBorder = 0;
		int themeShape = 1; // 0 - 3

		float themeHueShift = 0.0f;
		float themeSaturation = 1.0f;
		float themeTransparency = 1.0f;
		bool themeCustomAccent = false;
		float themeAccentR = 0.26f;
		float themeAccentG = 0.59f;
		float themeAccentB = 0.98f;
	};
}