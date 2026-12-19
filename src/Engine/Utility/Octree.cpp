#include "Octree.h"
#include "Components/MeshRenderer.h"
#include <Components/SpriteRenderer.h>
#include <Utility/Gizmos.h>

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <utility>

namespace Engine
{
	static bool Slab(float o, float d, float mn, float mx, float& tNear, float& tFar)
	{
		if (fabsf(d) < 1e-8f) return o >= mn && o <= mx;
		float t1 = (mn - o) / d, t2 = (mx - o) / d;
		if (t1 > t2) std::swap(t1, t2);
		tNear = std::max(tNear, t1);
		tFar = std::min(tFar, t2);
		return tNear <= tFar;
	}

	static bool RayHitsBox(const Vector3& o, const Vector3& d, const Vector3& mn, const Vector3& mx)
	{
		float tNear = 0.0f, tFar = FLT_MAX;
		return Slab(o.x, d.x, mn.x, mx.x, tNear, tFar)
			&& Slab(o.y, d.y, mn.y, mx.y, tNear, tFar)
			&& Slab(o.z, d.z, mn.z, mx.z, tNear, tFar);
	}

	AABB Octree::MakeAABB(const Vector3& mn, const Vector3& mx)
	{
		std::vector<Vector3> v = {
			Vector3(mn.x, mn.y, mn.z), Vector3(mx.x, mn.y, mn.z), Vector3(mx.x, mx.y, mn.z), Vector3(mn.x, mx.y, mn.z),
			Vector3(mn.x, mn.y, mx.z), Vector3(mx.x, mn.y, mx.z), Vector3(mx.x, mx.y, mx.z), Vector3(mn.x, mx.y, mx.z)
		};
		AABB box;
		box.SetVertices(v);
		return box;
	}

	bool Octree::GetWorldBounds(const std::shared_ptr<GameObject>& go, Vector3& mn, Vector3& mx)
	{
		const Bounds b = go->GetRendererBounds();
		if (!b.valid) return false;
		mn = b.min;
		mx = b.max;
		return true;
	}

	Octree::Octree(const AABB& sceneAABB, uint32_t maxDepth, uint32_t maxObjectsPerNode) : maxDepth(maxDepth), maxObjectsPerNode(maxObjectsPerNode)
	{
		root = std::make_unique<Node>(sceneAABB.GetMin(), sceneAABB.GetMax());
	}

	bool Octree::Insert(const std::shared_ptr<GameObject>& gameObject)
	{
		if (!root || !gameObject) return false;
		Entry e;
		e.object = gameObject;
		if (!GetWorldBounds(gameObject, e.min, e.max)) return false;
		e.box = MakeAABB(e.min, e.max);
		InsertInternal(*root, std::move(e), 0);
		return true;
	}

	Octree::Node* Octree::ChildContaining(Node& node, const Entry& e)
	{
		for (auto& c : node.children)
			if (e.min.x >= c->min.x && e.max.x <= c->max.x &&
				e.min.y >= c->min.y && e.max.y <= c->max.y &&
				e.min.z >= c->min.z && e.max.z <= c->max.z)
				return c.get();
		return nullptr;
	}

	void Octree::InsertInternal(Node& node, Entry entry, uint32_t depth)
	{
		if (!node.IsLeaf())
		{
			if (Node* child = ChildContaining(node, entry))
			{
				InsertInternal(*child, std::move(entry), depth + 1);
				return;
			}
			node.entries.push_back(std::move(entry));
			return;
		}

		node.entries.push_back(std::move(entry));
		if (node.entries.size() <= maxObjectsPerNode || depth >= maxDepth) return;

		Subdivide(node);
		std::vector<Entry> old = std::move(node.entries);
		node.entries.clear();
		for (Entry& e : old) InsertInternal(node, std::move(e), depth);
	}

	void Octree::Subdivide(Node& node)
	{
		const Vector3 mn = node.min, mx = node.max;
		const Vector3 c((mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f, (mn.z + mx.z) * 0.5f);

		for (int i = 0; i < 8; ++i)
		{
			const Vector3 childMin((i & 1) ? c.x : mn.x, (i & 2) ? c.y : mn.y, (i & 4) ? c.z : mn.z);
			const Vector3 childMax((i & 1) ? mx.x : c.x, (i & 2) ? mx.y : c.y, (i & 4) ? mx.z : c.z);
			node.children[i] = std::make_unique<Node>(childMin, childMax);
		}
	}

	bool Octree::Remove(const std::shared_ptr<GameObject>& gameObject)
	{
		return root && RemoveInternal(*root, gameObject);
	}

	bool Octree::RemoveInternal(Node& node, const std::shared_ptr<GameObject>& gameObject)
	{
		auto it = std::find_if(node.entries.begin(), node.entries.end(),
			[&](const Entry& e) { return e.object == gameObject; });
		if (it != node.entries.end())
		{
			node.entries.erase(it);
			return true;
		}
		if (!node.IsLeaf())
			for (auto& c : node.children)
				if (RemoveInternal(*c, gameObject)) return true;
		return false;
	}

	void Octree::Clear() { root.reset(); }

	void Octree::DebugDraw() const
	{
		if (!root) return;
		Gizmos::matrix = Matrix4x4::identity;
		DebugDrawInternal(*root, 0);
	}

	static void DrawBox(const Vector3& a, const Vector3& b)
	{
		const Vector3 v[8] = {
			Vector3(a.x, a.y, a.z), Vector3(b.x, a.y, a.z), Vector3(b.x, b.y, a.z), Vector3(a.x, b.y, a.z),
			Vector3(a.x, a.y, b.z), Vector3(b.x, a.y, b.z), Vector3(b.x, b.y, b.z), Vector3(a.x, b.y, b.z)
		};
		for (int i = 0; i < 4; ++i)
		{
			Gizmos::DrawLine(v[i], v[(i + 1) % 4]);
			Gizmos::DrawLine(v[i + 4], v[(i + 1) % 4 + 4]);
			Gizmos::DrawLine(v[i], v[i + 4]);
		}
	}

	void Octree::DebugDrawInternal(const Node& node, uint32_t depth) const
	{
		const float t = maxDepth ? static_cast<float>(depth) / maxDepth : 0.0f;
		Gizmos::color = Color(t, 1.0f - t, 0.2f, 1.0f);
		DrawBox(node.min, node.max);

		Gizmos::color = Color(1.0f, 1.0f, 0.0f, 1.0f);
		for (const Entry& e : node.entries) DrawBox(e.min, e.max);

		if (!node.IsLeaf())
			for (const auto& c : node.children)
				DebugDrawInternal(*c, depth + 1);
	}

	void Octree::CollectIntersectingObjectsWithRay(const Vector3& rayOrigin, const Vector3& rayDirection, std::vector<std::shared_ptr<GameObject>>& objects) const
	{
		if (root) RayInternal(*root, true, rayOrigin, rayDirection, objects);
	}
	
	void Octree::CollectObjectsInsideFrustum(const Frustum& frustum, std::vector<std::shared_ptr<GameObject>>& objects) const {
		if (root) FrustumInternal(*root, true, frustum, objects);
	}


	void Octree::RayInternal(const Node& node, bool isRoot, const Vector3& origin, const Vector3& dir, std::vector<std::shared_ptr<GameObject>>& objects) const
	{
		if (!isRoot && !RayHitsBox(origin, dir, node.min, node.max)) return;

		for (const Entry& e : node.entries)
			if (e.object->IsActive() && RayHitsBox(origin, dir, e.min, e.max))
				objects.push_back(e.object);

		if (!node.IsLeaf())
			for (const auto& c : node.children)
				RayInternal(*c, false, origin, dir, objects);
	}

	void Octree::FrustumInternal(const Node& node, bool isRoot, const Frustum& frustum, std::vector<std::shared_ptr<GameObject>>& objects) const
	{
		if (!isRoot && !frustum.IsInFrustum(node.box)) return;

		for (const Entry& e : node.entries)
			if (e.object->IsActive() && frustum.IsInFrustum(e.box))
				objects.push_back(e.object);

		if (!node.IsLeaf())
			for (const auto& c : node.children)
				FrustumInternal(*c, false, frustum, objects);
	}

	void Octree::UpdateObjectsVisibility(const std::shared_ptr<Frustum>& frustum, Stats& stats)
	{
		if (root && frustum) VisibilityInternal(*root, true, *frustum, stats);
	}

	void Octree::VisibilityInternal(Node& node, bool isRoot, Frustum& frustum, Stats& stats)
	{
		if (!isRoot)
		{
			if (node.IsLeaf() && node.entries.empty()) return;
			++stats.nodeTests;
			if (!frustum.IsInFrustum(node.box)) return;
		}

		for (Entry& e : node.entries)
		{
			++stats.objectTests;
			if (frustum.IsInFrustum(e.box)) e.object->SetVisible(true);
		}

		if (!node.IsLeaf())
			for (auto& c : node.children)
				VisibilityInternal(*c, false, frustum, stats);
	}
}