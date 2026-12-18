#include "Raycast.h"
#include <Components/Mesh.h>

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <utility>

namespace Engine
{
	Raycast::Raycast(ImVec2 mousePosition, Vector2 viewportSize, const Matrix4x4& projectionMatrix, const Matrix4x4& viewMatrix)
	{
		const float x = 2.0f * mousePosition.x / viewportSize.x - 1.0f;
		const float y = 1.0f - 2.0f * mousePosition.y / viewportSize.y;

		const Matrix4x4 invViewProj = (projectionMatrix * viewMatrix).Inverse();
		auto unproject = [&](float z) {
			const Vector4 p = invViewProj.MultiplyVector4(Vector4(x, y, z, 1.0f));
			return Vector3(p.x / p.w, p.y / p.w, p.z / p.w);
			};

		rayInitialPosition = unproject(-1.0f);
		rayDirection = (unproject(1.0f) - rayInitialPosition).normalized();
	}

	bool Raycast::IntersectRayAABB(const Vector3& boxMin, const Vector3& boxMax, float& t) const
	{
		float tNear = 0.0f, tFar = FLT_MAX;
		auto slab = [&](float o, float d, float mn, float mx) {
			if (fabsf(d) < 1e-8f) return o >= mn && o <= mx;
			float t1 = (mn - o) / d, t2 = (mx - o) / d;
			if (t1 > t2) std::swap(t1, t2);
			tNear = std::max(tNear, t1);
			tFar = std::min(tFar, t2);
			return tNear <= tFar;
			};

		if (!slab(rayInitialPosition.x, rayDirection.x, boxMin.x, boxMax.x) ||
			!slab(rayInitialPosition.y, rayDirection.y, boxMin.y, boxMax.y) ||
			!slab(rayInitialPosition.z, rayDirection.z, boxMin.z, boxMax.z)) return false;
		t = tNear;
		return true;
	}

	static bool RayTriangle(const Vector3& origin, const Vector3& dir, const Vector3& v0, const Vector3& v1, const Vector3& v2, float& t)
	{
		const Vector3 edge1 = v1 - v0, edge2 = v2 - v0;
		const Vector3 p = Vector3::Cross(dir, edge2);
		const float determinant = Vector3::Dot(edge1, p);
		if (fabsf(determinant) < 1e-12f) return false;

		const float inv = 1.0f / determinant;
		const Vector3 s = origin - v0;
		const float u = Vector3::Dot(s, p) * inv;
		if (u < 0.0f || u > 1.0f) return false;

		Vector3 q = Vector3::Cross(s, edge1);
		const float v = Vector3::Dot(dir, q) * inv;
		if (v < 0.0f || u + v > 1.0f) return false;

		t = Vector3::Dot(edge2, q) * inv;
		return t >= 0.0f;
	}

	bool Raycast::IntersectRayMesh(const Mesh& mesh, const Matrix4x4& world, float& t) const
	{
		const auto& vertices = mesh.GetVertices();
		const auto& indices = mesh.GetIndices();

		const Matrix4x4 invWorld = world.Inverse();
		const Vector3 end(rayInitialPosition.x + rayDirection.x, rayInitialPosition.y + rayDirection.y, rayInitialPosition.z + rayDirection.z);
		const Vector3 origin = invWorld.MultiplyPoint(rayInitialPosition);
		const Vector3 dir = invWorld.MultiplyPoint(end) - origin;

		auto position = [&](uint32_t i) {
			const auto& p = vertices[i].position;
			return Vector3(p.x, p.y, p.z);
			};

		bool hit = false;
		float best = FLT_MAX;
		for (size_t i = 0; i + 2 < indices.size(); i += 3)
		{
			float current;
			if (RayTriangle(origin, dir, position(indices[i]), position(indices[i + 1]), position(indices[i + 2]), current) && current < best)
			{
				best = current;
				hit = true;
			}
		}
		if (hit) t = best;
		return hit;
	}
}