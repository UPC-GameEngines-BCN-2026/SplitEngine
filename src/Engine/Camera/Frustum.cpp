#include "Frustum.h"
#include <vector>

bool Frustum::IsInFrustum(AABB aabb) const
{
	std::vector<Vector3> vertices = aabb.GetVertices();

	for (int i = 0; i < 8; ++i) {
		if (IsOnPositiveSide(vertices[i])) return true;
	}
	return false;
}

bool Frustum::IsOnPositiveSide(Vector3 point) const {
	if ((topFace.normal.x * point.x + topFace.normal.y * point.y + topFace.normal.z * point.z + topFace.distance) < 0) return false;
	if ((bottomFace.normal.x * point.x + bottomFace.normal.y * point.y + bottomFace.normal.z * point.z + bottomFace.distance) < 0) return false;
	if ((rightFace.normal.x * point.x + rightFace.normal.y * point.y + rightFace.normal.z * point.z + rightFace.distance) < 0) return false;
	if ((leftFace.normal.x * point.x + leftFace.normal.y * point.y + leftFace.normal.z * point.z + leftFace.distance) < 0) return false;
	if ((farFace.normal.x * point.x + farFace.normal.y * point.y + farFace.normal.z * point.z + farFace.distance) < 0) return false;
	if ((nearFace.normal.x * point.x + nearFace.normal.y * point.y + nearFace.normal.z * point.z + nearFace.distance) < 0) return false;
	return true;
}

void Frustum::SetTopFace(Vector4 v) { topFace.distance = v.w; topFace.normal = Vector3{ v.x,v.y,v.z }; }
void Frustum::SetBottomFace(Vector4 v) { bottomFace.distance = v.w; bottomFace.normal = Vector3{ v.x,v.y,v.z }; }
void Frustum::SetRightFace(Vector4 v) { rightFace.distance = v.w; rightFace.normal = Vector3{ v.x,v.y,v.z }; }
void Frustum::SetLeftFace(Vector4 v) { leftFace.distance = v.w; leftFace.normal = Vector3{ v.x,v.y,v.z }; }
void Frustum::SetFarFace(Vector4 v) { farFace.distance = v.w; farFace.normal = Vector3{ v.x,v.y,v.z }; }
void Frustum::SetNearFace(Vector4 v) { nearFace.distance = v.w; nearFace.normal = Vector3{ v.x,v.y,v.z }; }
