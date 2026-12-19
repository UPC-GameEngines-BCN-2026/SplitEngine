#pragma once
#include "WindowsManager.h"

namespace Editor
{
	class LayersWindow : public WindowsManager
	{
	public:
		LayersWindow();

		void DrawWindow() override;
	};
}