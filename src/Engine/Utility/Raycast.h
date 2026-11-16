#pragma once

#include "imgui.h"
#include "Math/Vector3.h"
#include "Math/Matrix4x4.h"

class Raycast
{
public:
	Raycast() {};
	Raycast(ImVec2 mousePosition, Vector2 windowSize, Vector3 cameraPosition, Matrix4x4 projectionMatrix, Matrix4x4 viewMatrix);

    bool IntersectRayAABB(Vector3 boxMin, Vector3 boxMax);
	


private:
	Vector3 rayDirection;
	Vector3 rayInitialPosition;
};