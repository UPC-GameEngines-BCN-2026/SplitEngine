#pragma once

#include <glad/glad.h>
#include <Math/Vector3.h>
#include <Math/Vector2.h>
#include <Math/Matrix4x4.h>
#include <Utility/Color.h>
#include <vector>

class Gizmos
{
public:
	static void Init();
	static void CleanUp();

	static void Flush(const Matrix4x4& view, const Matrix4x4& projection);

	static void DrawFrustum(Vector3 center, float fov, float nearPlane, float farPlane, float aspect);

	static void DrawLine(Vector3 from, Vector3 to);

	static void DrawCube(Vector3 center, Vector3 size);
	static void DrawWireCube(Vector3 center, Vector3 size);

	static void DrawSphere(Vector3 center, float radius);
	static void DrawWireSphere(Vector3 center, float radius);

public:
	static inline Color color = Color::white;
	static inline Matrix4x4 matrix = Matrix4x4::identity;
	static inline GLuint program = 0;

private:
	struct Vertex
	{
		float x, y, z;
		float r, g, b, a;
	};
	
	static inline std::vector<Vertex> vertices;
	static inline GLuint VAO = 0, VBO = 0;
	static inline GLint location = -1;
};