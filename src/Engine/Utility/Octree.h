#pragma once

#include "AABB.h"
#include "Camera/Frustum.h"
#include "GameObject/GameObject.h"
#include <vector>

class Octree
{
private:
	struct Node
	{
		static const size_t CHILD_NODE_COUNT = 8;

		AABB aabb;
		std::vector<std::shared_ptr<GameObject>> gameObjects = std::vector<std::shared_ptr<GameObject>>(0);
		std::array<std::shared_ptr<Node>, CHILD_NODE_COUNT> children;
		bool isLeaf = true;

		Node() = default;
		Node(const AABB& nodeAABB);

		bool IsLeaf() const;
	};

	std::shared_ptr<Node> root;
	uint32_t maxDepth;
	uint32_t maxObjectsPerNode;

	void InsertInternal(std::shared_ptr<Node> node, std::shared_ptr<GameObject> gameObject, uint32_t depth);
	void RemoveInternal(std::shared_ptr<Node> node, std::shared_ptr<GameObject> gameObject, uint32_t depth);
	void ClearInternal(std::shared_ptr<Node> node);

	void Subdivide(std::shared_ptr<Node> parentNode);

	void DebugDrawInternal(std::shared_ptr<Node> node, const glm::vec3& color) const;

	void CollectIntersectingObjectsWithRayInternal(std::shared_ptr<Node> node, const glm::vec3& rayOrigin, const glm::vec3& rayDirection, std::vector<std::shared_ptr<GameObject>>& objects) const;
	void UpdateObjectsVisibilityInternal(std::shared_ptr<Node> node, const std::shared_ptr <Frustum> frustum);

public:
	Octree();
	Octree(const AABB& sceneAABB, uint32_t maxDepth = 5, uint32_t maxObjectsPerNode = 5);
	~Octree();

	void Insert(std::shared_ptr<GameObject> gameObject);
	void Remove(std::shared_ptr<GameObject> gameObject);
	void Clear();
	void DebugDraw(const glm::vec3& color) const;

	void CollectIntersectingObjectsWithRay(const glm::vec3& rayOrigin, const glm::vec3& rayDirection, std::vector<std::shared_ptr<GameObject>>& objects) const;
	void UpdateObjectsVisibility(const std::shared_ptr <Frustum> frustum);
};

