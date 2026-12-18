#pragma once

#include <glad/glad.h>
#include <memory>
#include <vector>
#include <Math/Vector2.h>
#include <Math/Vector3.h>
#include <Math/Vector4.h>
#include <Math/Matrix4x4.h>
#include <Utility/Color.h>
#include <Scene/Scene.h>
#include <Render/VBO.h>
#include <Render/VAO.h>
#include <Render/Shader.h>

namespace Engine
{
	class Gizmos
	{
	public:
		static void Init(Shader* shader);
		static void Begin() { active = true; }
		static void End() { active = false; }
		static void CleanUp();

		static void Flush(const Matrix4x4& view, const Matrix4x4& projection);

		static void DrawFrustum(Vector3 center, float fov, float nearPlane, float farPlane, float aspect);

		static void DrawLine(Vector3 from, Vector3 to);

		static void DrawCube(Vector3 center, Vector3 size);
		static void DrawWireCube(Vector3 center, Vector3 size);

		static void DrawSphere(Vector3 center, float radius);
		static void DrawWireSphere(Vector3 center, float radius);

	private:
		static Vector3 Transform(const Vector3& point);
		static void AddTriangle(const Vector3& a, const Vector3& b, const Vector3& c);
		static void Corners(Vector3 center, Vector3 size, Vector3 outCorners[8]);

	public:
		static inline Color color = Color::white;
		static inline Matrix4x4 matrix = Matrix4x4::identity;

	private:
		struct Vertex
		{
			float x, y, z;
			float r, g, b, a;
		};

		static inline bool active = false;
		friend class Scene;

		static inline Shader* shader = nullptr;
		static inline std::unique_ptr<VAO> vao;

		static inline std::vector<Vertex> vertices;
		static inline std::vector<Vertex> triangles;
		static inline float lineWidth = 1.0f;
	};
}