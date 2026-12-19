#include "Frustum.h"
#include <PrintLog/Log.h>
#include <vector>


namespace Engine
{
	bool Frustum::IsInFrustum(AABB aabb) const
	{
		std::vector<Vector3> vertices = aabb.GetVertices();
		int inCount = 0;
		for (int i = 0; i < 6; ++i) {
			for (int j = 0; j < 8; ++j) {
				if (IsOnPositiveSide(vertices[j], planes[i])) {
					inCount++;
					break;
				}
			}
		}
		if (inCount == 6) return true;
		return false;


	}

	bool Frustum::IsOnPositiveSide(Vector3 point, Plane plane) const {
		if ((plane.normal.x * point.x + plane.normal.y * point.y + plane.normal.z * point.z + plane.distance) < 0) return false;
		return true;
	}

	void Frustum::SetTopFace(Vector4 v) { planes[0].distance = v.w; planes[0].normal = Vector3{v.x,v.y,v.z}; }
	void Frustum::SetBottomFace(Vector4 v) { planes[1].distance = v.w; planes[1].normal = Vector3{ v.x,v.y,v.z }; }
	void Frustum::SetRightFace(Vector4 v) { planes[2].distance = v.w; planes[2].normal = Vector3{ v.x,v.y,v.z }; }
	void Frustum::SetLeftFace(Vector4 v) { planes[3].distance = v.w; planes[3].normal = Vector3{ v.x,v.y,v.z }; }
	void Frustum::SetFarFace(Vector4 v) { planes[4].distance = v.w; planes[4].normal = Vector3{ v.x,v.y,v.z }; }
	void Frustum::SetNearFace(Vector4 v) { planes[5].distance = v.w; planes[5].normal = Vector3{ v.x,v.y,v.z }; }
}