#include "Gizmos.h"
#include <PrintLog/Log.h>

namespace Engine
{
	void Gizmos::Init(Shader* s)
	{
		shader = s;

		VertexLayout l{};
		l.stride = sizeof(Vertex);
		l.attributes = { {0, 3, 0}, {1, 4, 3 * sizeof(float)} };

		vao = std::make_unique<VAO>();
		vao->AddVBO(std::make_unique<VBO>(nullptr, 0, GL_DYNAMIC_DRAW), l);
		VAO::Unbind();
	}

	void Gizmos::CleanUp()
	{
		vao.reset();
		shader = nullptr;
		vertices.clear();
		triangles.clear();
	}

	void Gizmos::Flush(const Matrix4x4& view, const Matrix4x4& projection)
	{
		if (vertices.empty() && triangles.empty()) return;
		if (!shader || !shader->IsValid() || !vao) { vertices.clear(); triangles.clear(); return; }

		shader->Bind();
		shader->SetMat4("viewProj", projection * view);

		const GLboolean wasCull = glIsEnabled(GL_CULL_FACE);
		const GLboolean wasBlend = glIsEnabled(GL_BLEND);

		glDisable(GL_CULL_FACE);
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glLineWidth(lineWidth);

		vao->Bind();
		if (!triangles.empty())
		{
			vao->VB().SetData(triangles.data(), triangles.size() * sizeof(Vertex));
			glDrawArrays(GL_TRIANGLES, 0, (GLsizei)triangles.size());
		}
		if (!vertices.empty())
		{
			vao->VB().SetData(vertices.data(), vertices.size() * sizeof(Vertex));
			glDrawArrays(GL_LINES, 0, (GLsizei)vertices.size());
		}
		VAO::Unbind();

		if (!wasBlend) glDisable(GL_BLEND);
		if (wasCull)   glEnable(GL_CULL_FACE);

		vertices.clear();
		triangles.clear();
	}

	void Gizmos::DrawFrustum(Vector3 center, float fov, float nearPlane, float farPlane, float aspect)
	{
		if (!active) { LOG_WARNING("Gizmos can only be used inside OnDrawGizmos/Selected"); return; }

		float t = tanf(fov * 0.5f * 3.14159265359f / 180.0f);
		float nh = nearPlane * t;
		float nw = nh * aspect;
		float fh = farPlane * t;
		float fw = fh * aspect;

		Vector3 n[4] = {
			{ center.x - nw, center.y - nh, center.z - nearPlane },
			{ center.x + nw, center.y - nh, center.z - nearPlane },
			{ center.x + nw, center.y + nh, center.z - nearPlane },
			{ center.x - nw, center.y + nh, center.z - nearPlane }
		};

		Vector3 f[4] = {
			{ center.x - fw, center.y - fh, center.z - farPlane },
			{ center.x + fw, center.y - fh, center.z - farPlane },
			{ center.x + fw, center.y + fh, center.z - farPlane },
			{ center.x - fw, center.y + fh, center.z - farPlane }
		};

		for (int i = 0; i < 4; ++i)
		{
			DrawLine(n[i], n[(i + 1) % 4]);
			DrawLine(f[i], f[(i + 1) % 4]);
			DrawLine(n[i], f[i]);
		}
	}

	void Gizmos::DrawLine(Vector3 from, Vector3 to)
	{
		if (!active) { LOG_WARNING("Gizmos can only be used inside OnDrawGizmos/Selected"); return; }

		from = Transform(from);
		to = Transform(to);

		vertices.push_back({ from.x, from.y, from.z, color.r, color.g, color.b, color.a });
		vertices.push_back({ to.x, to.y, to.z, color.r, color.g, color.b, color.a });
	}

	void Gizmos::DrawCube(Vector3 center, Vector3 size)
	{
		if (!active) { LOG_WARNING("Gizmos can only be used inside OnDrawGizmos/Selected"); return; }

		Vector3 p[8];
		Corners(center, size, p);
		const int f[6][4] =
		{
			{ 0, 1, 2, 3 }, // front
			{ 4, 5, 6, 7 }, // back
			{ 0, 1, 5, 4 }, // bottom
			{ 2, 3, 7, 6 }, // top
			{ 0, 3, 7, 4 }, // left
			{ 1, 2, 6, 5 }  // right
		};

		for (auto& q : f)
		{
			AddTriangle(p[q[0]], p[q[1]], p[q[2]]);
			AddTriangle(p[q[0]], p[q[2]], p[q[3]]);
		}
	}

	void Gizmos::DrawWireCube(Vector3 center, Vector3 size)
	{
		if (!active) { LOG_WARNING("Gizmos can only be used inside OnDrawGizmos/Selected"); return; }

		Vector3 p[8];
		Corners(center, size, p);

		for (int i = 0; i < 4; ++i)
		{
			DrawLine(p[i], p[(i + 1) % 4]);
			DrawLine(p[i + 4], p[(i + 1) % 4 + 4]);
			DrawLine(p[i], p[i + 4]);
		}
	}

	void Gizmos::DrawSphere(Vector3 center, float radius)
	{
		if (!active) { LOG_WARNING("Gizmos can only be used inside OnDrawGizmos/Selected"); return; }

		const int stacks = 12;
		const int slices = 24;
		const float pi = 3.14159265359f;

		auto P = [&](int i, int j)
			{
				float phi = pi * i / stacks;
				float theta = 2 * pi * j / slices;

				return Vector3(
					center.x + radius * sinf(phi) * cosf(theta),
					center.y + radius * cosf(phi),
					center.z + radius * sinf(phi) * sinf(theta)
				);
			};

		for (int i = 0; i < stacks; ++i)
		{
			for (int j = 0; j < slices; ++j)
			{
				Vector3 a = P(i, j);
				Vector3 b = P(i + 1, j);
				Vector3 c = P(i + 1, j + 1);
				Vector3 d = P(i, j + 1);
				AddTriangle(a, b, c);
				AddTriangle(a, c, d);
			}
		}
	}

	void Gizmos::DrawWireSphere(Vector3 center, float radius)
	{
		if (!active) { LOG_WARNING("Gizmos can only be used inside OnDrawGizmos/Selected"); return; }

		const int segments = 32;
		const float step = 6.28318530717f / segments;

		for (int i = 0; i < segments; ++i)
		{
			float a = i * step;
			float b = (i + 1) * step;

			DrawLine({ center.x + cosf(a) * radius, center.y + sinf(a) * radius, center.z }, { center.x + cosf(b) * radius, center.y + sinf(b) * radius, center.z });
			DrawLine({ center.x + cosf(a) * radius, center.y, center.z + sinf(a) * radius }, { center.x + cosf(b) * radius, center.y, center.z + sinf(b) * radius });
			DrawLine({ center.x, center.y + cosf(a) * radius, center.z + sinf(a) * radius }, { center.x, center.y + cosf(b) * radius, center.z + sinf(b) * radius });
		}
	}

	Vector3 Gizmos::Transform(const Vector3& point)
	{
		Vector4 r = matrix.MultiplyVector4(Vector4(point.x, point.y, point.z, 1.0f));
		return Vector3(r.x, r.y, r.z);
	}

	void Gizmos::AddTriangle(const Vector3& a, const Vector3& b, const Vector3& c)
	{
		for (Vector3 point : { a, b, c })
		{
			point = Transform(point);
			triangles.push_back({ point.x, point.y, point.z, color.r, color.g, color.b, color.a });
		}
	}

	void Gizmos::Corners(Vector3 center, Vector3 size, Vector3 outCorners[8])
	{
		float hx = size.x * 0.5f;
		float hy = size.y * 0.5f;
		float hz = size.z * 0.5f;

		Vector3 q[8] =
		{
			{ center.x - hx, center.y - hy, center.z - hz },
			{ center.x + hx, center.y - hy, center.z - hz },
			{ center.x + hx, center.y + hy, center.z - hz },
			{ center.x - hx, center.y + hy, center.z - hz },
			{ center.x - hx, center.y - hy, center.z + hz },
			{ center.x + hx, center.y - hy, center.z + hz },
			{ center.x + hx, center.y + hy, center.z + hz },
			{ center.x - hx, center.y + hy, center.z + hz }
		};

		for (int i = 0; i < 8; ++i) outCorners[i] = q[i];
	}
}