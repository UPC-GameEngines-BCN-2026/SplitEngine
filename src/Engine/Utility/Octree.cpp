#include "Octree.h"
#include "Components/MeshRenderer.h"
#include <Components/SpriteRenderer.h>

static bool Slab(float o, float d, float mn, float mx, float& tNear, float& tFar)
{
	if (fabsf(d) < 1e-8f) return o >= mn && o <= mx;
	float t1 = (mn - o) / d, t2 = (mx - o) / d;
	if (t1 > t2) std::swap(t1, t2);
	tNear = std::max(tNear, t1);
	tFar = std::min(tFar, t2);
	return tNear <= tFar;
}

Octree::Node::Node(const AABB& nodeAABB) {
	aabb = nodeAABB;
	children.fill(nullptr);
	isLeaf = true;
}

bool Octree::Node::IsLeaf() const { 
	return isLeaf;
}

void Octree::InsertInternal(std::shared_ptr<Node> node, std::shared_ptr<GameObject> gameObject, uint32_t depth){
	bool insertInChildren = false;
	std::vector<Vector3> v;
	if (auto mr = gameObject->TryGetComponent<MeshRenderer>()) v = mr->GetAABBsMinMax();
	else if (auto sr = gameObject->TryGetComponent<SpriteRenderer>()) v = sr->GetAABBsMinMax();
	else return;
	if (!v.empty() && node->aabb.isInside(v[0], v[1])) {
		if (node->IsLeaf()) {
			if (node->gameObjects.size() == maxObjectsPerNode && depth != maxDepth) {
				Subdivide(node);
				node->isLeaf = false;
				insertInChildren = true;
				for (int i = 0; i < maxObjectsPerNode; ++i) {
					for (int j = 0; j < node->CHILD_NODE_COUNT; ++j) {
						InsertInternal(node->children[j], node->gameObjects[i], depth + 1);
					}
				}
				ClearInternal(node);
			}
			else node->gameObjects.push_back(gameObject);

		}
		else insertInChildren = true;
		if (insertInChildren) for (int i = 0; i < node->CHILD_NODE_COUNT; ++i) {
			InsertInternal(node->children[i], gameObject, depth + 1);
		}
	}
}
void Octree::RemoveInternal(std::shared_ptr<Node> node, std::shared_ptr<GameObject> gameObject, uint32_t depth) {}

void Octree::ClearInternal(std::shared_ptr<Node> node) {
	node->gameObjects.clear();
	node->gameObjects = std::vector<std::shared_ptr<GameObject>>(0);
}

void Octree::Subdivide(std::shared_ptr<Node> parentNode) {
	Vector3 min = parentNode->aabb.SearchMin();
	Vector3 max = parentNode->aabb.SearchMax();
	float centerX = (max.x + min.x)/2;
	float centerY = (max.y + min.y)/2;
	float centerZ = (max.z + min.z)/2;
	std::vector<Vector3> vParent = parentNode->aabb.GetVertices();
	for (int i = 0; i < 8; i++) {
		AABB aabb;
		Vector3 currentV = vParent[i];
		std::vector<Vector3> v(8);
		v[0] = currentV;
		v[1] = Vector3(currentV.x, centerY, centerZ);
		v[2] = Vector3(centerX, currentV.y, centerZ);
		v[3] = Vector3(centerX, centerY, currentV.z);
		v[4] = Vector3(currentV.x, currentV.y, centerZ);
		v[5] = Vector3(currentV.x, centerY, currentV.z);
		v[6] = Vector3(centerX, currentV.y, currentV.z);
		v[7] = Vector3(centerX, centerY, centerZ);

		aabb.SetVertices(v);
		std::shared_ptr<Node> node = std::make_shared<Node>(Node(aabb));
		node->aabb = aabb;
		parentNode->children[i] = node;
	}
	
}

void Octree::DebugDrawInternal(std::shared_ptr<Node> node, const glm::vec3& color) const {
}

// slab method for AABB and ray intersection
// if tNear > tFar then there's no intersection
void Octree::CollectIntersectingObjectsWithRayInternal(std::shared_ptr<Node> node, const Vector3& rayOrigin, const Vector3& rayDirection, std::vector<std::shared_ptr<GameObject>>& objects) const {
	Vector3 boxMin = node->aabb.SearchMin();
	Vector3 boxMax = node->aabb.SearchMax();

	float tNear = -FLT_MAX, tFar = FLT_MAX;
	const bool hit = Slab(rayOrigin.x, rayDirection.x, boxMin.x, boxMax.x, tNear, tFar)
		&& Slab(rayOrigin.y, rayDirection.y, boxMin.y, boxMax.y, tNear, tFar)
		&& Slab(rayOrigin.z, rayDirection.z, boxMin.z, boxMax.z, tNear, tFar);

	if (hit && tFar >= 0) 
	{
		if (node->IsLeaf()) objects.insert(objects.end(),node->gameObjects.begin(), node->gameObjects.end());
		else if (node->children[0]!=nullptr)
		{
			for (int i = 0; i < node->CHILD_NODE_COUNT; ++i)
			CollectIntersectingObjectsWithRayInternal(node->children[i], rayOrigin, rayDirection, objects);
		}
	}
}

void Octree::UpdateObjectsVisibilityInternal(std::shared_ptr<Node> node, const std::shared_ptr <Frustum> frustum) {
	if (frustum->IsInFrustum(node->aabb)) {
		if (node->IsLeaf()) {
			for (auto& gameObject : node->gameObjects) {
				gameObject->SetVisible(true);
			}
		}
		else for (int i = 0; i < node->CHILD_NODE_COUNT; ++i) {
			UpdateObjectsVisibilityInternal(node->children[i], frustum);
		}
	}
}


Octree::Octree(const AABB& sceneAABB, uint32_t maxDepth, uint32_t maxObjectsPerNode) {
	this->maxDepth = maxDepth;
	this->maxObjectsPerNode = maxObjectsPerNode;
	root = std::make_unique<Node>(Node(sceneAABB));
}

Octree::~Octree() {}
Octree::Octree() = default;

void Octree::Insert(std::shared_ptr<GameObject> gameObject) {
	InsertInternal(root, gameObject, 0);
}
void Octree::Remove(std::shared_ptr<GameObject> gameObject) {}
void Octree::Clear() {}
void Octree::DebugDraw(const glm::vec3& color) const {
	DebugDrawInternal(root,color);
}

void Octree::CollectIntersectingObjectsWithRay(const Vector3& rayOrigin, const Vector3& rayDirection, std::vector<std::shared_ptr<GameObject>>& objects) const {
	CollectIntersectingObjectsWithRayInternal(root, rayOrigin, rayDirection, objects);
	std::sort(objects.begin(), objects.end());
	objects.erase(std::unique(objects.begin(), objects.end()), objects.end());
}

void Octree::UpdateObjectsVisibility(const std::shared_ptr <Frustum> frustum) {
	UpdateObjectsVisibilityInternal(root, frustum);
}