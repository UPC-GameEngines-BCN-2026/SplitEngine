#pragma once

#include "imgui.h"
#include "Math/Vector3.h"
#include "Math/Matrix4x4.h"

namespace Engine
{
	class Mesh;

	class Raycast
	{
	public:
		Raycast(ImVec2 mousePosition, Vector2 viewportSize, const Matrix4x4& projectionMatrix, const Matrix4x4& viewMatrix);

		bool IntersectRayAABB(const Vector3& boxMin, const Vector3& boxMax, float& t) const;
		bool IntersectRayMesh(const Mesh& mesh, const Matrix4x4& world, float& t) const;

		const Vector3& GetDirection() const { return rayDirection; }
		const Vector3& GetInitialPosition() const { return rayInitialPosition; }

	private:
		Vector3 rayDirection;
		Vector3 rayInitialPosition;
	};
}