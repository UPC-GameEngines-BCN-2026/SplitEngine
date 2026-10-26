#pragma once
#include "WindowsManager.h"
#include "Engine/Utility/CollisionMatrix.h"
#include "Engine/Utility/LayerManager.h"

class CollisionMatrixWindow : public WindowsManager
{
public:
	CollisionMatrixWindow();

	void DrawWindow() override;

	void DrawCollisionMatrix();
};