#include "Octree.h"
#include "Components/MeshRenderer.h"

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
	if (gameObject->GetComponent<MeshRenderer>()) v = gameObject->GetComponent<MeshRenderer>()->GetAABBsMinMax();
	else return;
	if (node->aabb.isInside(v[0], v[1])) {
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
	Vector3 min = parentNode->aabb.GetMin();
	Vector3 max = parentNode->aabb.GetMax();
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

void Octree::CollectIntersectingObjectsWithRayInternal(std::shared_ptr<Node> node, const glm::vec3& rayOrigin, const glm::vec3& rayDirection, std::vector<std::shared_ptr<GameObject>>& objects) const {}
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

void Octree::CollectIntersectingObjectsWithRay(const glm::vec3& rayOrigin, const glm::vec3& rayDirection, std::vector<std::shared_ptr<GameObject>>& objects) const {}
void Octree::UpdateObjectsVisibility(const std::shared_ptr <Frustum> frustum) {
	UpdateObjectsVisibilityInternal(root, frustum);
}