#pragma once
#include "WindowsManager.h"

namespace Editor
{
	class AboutWindow : public WindowsManager
	{
	public:
		AboutWindow();

		void DrawWindow() override;
	};
}