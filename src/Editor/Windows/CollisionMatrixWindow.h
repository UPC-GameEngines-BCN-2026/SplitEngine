#pragma once
#include "WindowsManager.h"
#include "Utility/CollisionMatrix.h"
#include "Utility/LayerManager.h"

namespace Editor
{
	class CollisionMatrixWindow : public WindowsManager
	{
	public:
		CollisionMatrixWindow();

		void DrawWindow() override;

		void DrawCollisionMatrix();
	};
}