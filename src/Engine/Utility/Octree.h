#pragma once

#include "AABB.h"
#include "Camera/Frustum.h"
#include "GameObject/GameObject.h"

#include <array>
#include <cstdint>
#include <memory>
#include <vector>

namespace Engine
{
	class Octree
	{
	public:
		struct Stats
		{
			uint32_t nodeTests = 0;
			uint32_t objectTests = 0;
			uint32_t Total() const { return nodeTests + objectTests; }
		};

		Octree() = default;
		Octree(const AABB& sceneAABB, uint32_t maxDepth = 5, uint32_t maxObjectsPerNode = 5);

		bool Insert(const std::shared_ptr<GameObject>& gameObject);
		bool Remove(const std::shared_ptr<GameObject>& gameObject);
		void Clear();

		void DebugDraw() const;

		void CollectIntersectingObjectsWithRay(const Vector3& rayOrigin, const Vector3& rayDirection, std::vector<std::shared_ptr<GameObject>>& objects) const;
		void CollectObjectsInsideFrustum(const Frustum& frustum, std::vector<std::shared_ptr<GameObject>>& objects) const;

		void UpdateObjectsVisibility(const std::shared_ptr<Frustum>& frustum, Stats& stats);

		static bool GetWorldBounds(const std::shared_ptr<GameObject>& go, Vector3& mn, Vector3& mx);
		static AABB MakeAABB(const Vector3& mn, const Vector3& mx);

	private:
		struct Entry
		{
			std::shared_ptr<GameObject> object;
			Vector3 min, max;
			AABB box;
		};

		struct Node
		{
			Vector3 min, max;
			AABB box;
			std::vector<Entry> entries;
			std::array<std::unique_ptr<Node>, 8> children;

			Node(const Vector3& mn, const Vector3& mx) : min(mn), max(mx), box(MakeAABB(mn, mx)) {}
			bool IsLeaf() const { return !children[0]; }
		};

		std::unique_ptr<Node> root;
		uint32_t maxDepth = 5;
		uint32_t maxObjectsPerNode = 5;

		void InsertInternal(Node& node, Entry entry, uint32_t depth);
		bool RemoveInternal(Node& node, const std::shared_ptr<GameObject>& gameObject);
		void Subdivide(Node& node);
		static Node* ChildContaining(Node& node, const Entry& entry);

		void DebugDrawInternal(const Node& node, uint32_t depth) const;
		void RayInternal(const Node& node, bool isRoot, const Vector3& origin, const Vector3& dir,
			std::vector<std::shared_ptr<GameObject>>& objects) const;
			void FrustumInternal(const Node& node, bool isRoot, const Frustum& frustum, std::vector<std::shared_ptr<GameObject>>& objects) const;
		void VisibilityInternal(Node& node, bool isRoot, Frustum& frustum, Stats& stats);
	};
}
