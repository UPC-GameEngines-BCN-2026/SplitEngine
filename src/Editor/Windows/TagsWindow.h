#pragma once
#include "WindowsManager.h"

namespace Editor
{
	class TagsWindow : public WindowsManager
	{
	public:
		TagsWindow();

		void DrawWindow() override;
	};
}