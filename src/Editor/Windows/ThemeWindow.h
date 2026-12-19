#pragma once
#include "WindowsManager.h"

namespace Editor
{
	class ThemeWindow : public WindowsManager
	{
	public:
		ThemeWindow();

		void DrawWindow() override;

		void LoadTheme();

	private:
		void CreateTheme();
		int igThemeV3(int hue07, int alt07, int nav07, int lit01 = 0, int compact01 = 0, int border01 = 1, int shape0123 = 1);
		void ApplyTheme();
		void ResetDefaults();

	private:
		bool dirty = false;
	};
}