#pragma once

#include <Math/Vector3.h>
#include <Math/Vector2.h>
#include <Math/Matrix4x4.h>
#include <Utility/Color.h>

class Gizmos
{
public:
	static void DrawFrustum(Vector3 center, float fov, float nearPlane, float farPlane, float aspect);

	static void DrawLine(Vector2 from, Vector2 to);

	static void DrawCube(Vector3 center, Vector3 size);
	static void DrawWireCube(Vector3 center, Vector3 size);

	static void DrawSphere(Vector3 center, Vector3 radius);
	static void DrawWireSphere(Vector3 center, Vector3 radius);

public:
	static inline Color color = Color::red;
	static inline Matrix4x4 matrix = Matrix4x4::identity;
};