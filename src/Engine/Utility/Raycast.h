#pragma once

#include "imgui.h"
#include "GameObject/GameObject.h"	
#include "Math/Vector3.h"
#include "Math/Matrix4x4.h"

class Raycast
{
public:
	Raycast() {};
	Raycast(ImVec2 mousePosition, Vector2 windowSize, Vector3 cameraPosition, Matrix4x4 projectionMatrix, Matrix4x4 viewMatrix);

    void IntersectRayAABB(Vector3 boxMin, Vector3 boxMax, std::pair<std::shared_ptr<GameObject>, float>& t, const std::shared_ptr<GameObject>& object);

	const Vector3& GetDirection() const { return rayDirection; }
	const Vector3& GetInitialPosition() const { return rayInitialPosition; }
	


private:
	Vector3 rayDirection;
	Vector3 rayInitialPosition;
};