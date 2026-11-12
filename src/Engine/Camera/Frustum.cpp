#include "Frustum.h"

bool Frustum::IsInFrustum(std::shared_ptr<GameObject> gameObject)
{
	return true;
}

void Frustum::SetTopFace(Vector3 _pos, Vector3 _normal) { topFace.pos = _pos; topFace.normal = _normal; }
void Frustum::SetBottomFace(Vector3 _pos, Vector3 _normal) { bottomFace.pos = _pos; bottomFace.normal = _normal; }
void Frustum::SetRightFace(Vector3 _pos, Vector3 _normal) { rightFace.pos = _pos; rightFace.normal = _normal; }
void Frustum::SetLeftFace(Vector3 _pos, Vector3 _normal) { leftFace.pos = _pos; leftFace.normal = _normal; }
void Frustum::SetFarFace(Vector3 _pos, Vector3 _normal) { farFace.pos = _pos; farFace.normal = _normal; }
void Frustum::SetNearFace(Vector3 _pos, Vector3 _normal) { nearFace.pos = _pos; nearFace.normal = _normal; }
