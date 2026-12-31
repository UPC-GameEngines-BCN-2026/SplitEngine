#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include <functional>

#include "Utility/FileSystem.h"
#include "GameObject/GameObject.h"
#include "Camera/Frustum.h"
#include "Utility/Octree.h"

namespace Engine
{
	class CameraComponent;

	enum DrawMode {
		TEXTURED,
		TEXTURED_WIREFRAME,
		WIREFRAME,
		CHECKERS
	};

	class Scene : public Module
	{
	public:
		Scene();
		Scene(std::string name, int id = -1);
		~Scene();

		// Identity
		uint64_t GetId() const;
		std::string GetName() const;
		void SetName(std::string name);

		// Game loop
		bool Init() override;
		void Start() override;
		void PreUpdate(float dt) override;
		void Update(float dt) override;
		void PostUpdate(float dt) override;
		void Render(const Matrix4x4& view, const Matrix4x4& projection, const std::shared_ptr <Frustum>  frustum = nullptr) override;
		void Enable() override;
		void Disable() override;
		void Destroy() override;

		void DrawGizmos();

		// GameObjects management
		void AddGameObject(std::shared_ptr<GameObject> gameObject);
		void DestroyById(uint64_t id) const;
		void InitializePending();
		void ClearSelected();

		// Search
		std::shared_ptr<GameObject> FindGameObjectById(uint64_t id) const;
		std::shared_ptr<GameObject> Find(const std::string& name) const;
		std::shared_ptr<GameObject> FindObjectByName(const std::string& name) const { return Find(name); }

		template<class T>
		std::shared_ptr<T> FindAnyObjectByType(bool findInactive = false) const;

		template<class T>
		std::vector<std::shared_ptr<T>> FindAnyObjectsByType(bool findInactive = false) const;

		const std::unordered_map<uint64_t, std::shared_ptr<GameObject>> GetAllGameObjects(std::unordered_map<uint64_t, std::shared_ptr<GameObject>> objects = {}) const;
		const std::unordered_map<uint64_t, std::shared_ptr<GameObject>>& GetGameObjects() const;

		DrawMode GetDrawMode() const { return drawMode; }
		void UpdateVisibility(const std::shared_ptr<Frustum>& frustum);

		template<class T> void ForEachActive(T&& t) const;

		void DeleteSelectedObject(uint64_t id) const;
		std::vector<std::shared_ptr<GameObject>> GetObjectsInHierarchyOrder() const;

		void SetDrawMode(DrawMode drawMode);

		const Octree& GetOctree() const { return octree; }
		void RefreshOctreeAABB();

		void MarkOctreeDirty() { octreeDirty = true; } // Rebuilds completely the octree
		void MarkOctreeDirty(const std::shared_ptr<GameObject>& go) { if (go) octreeDirtyGO.insert(go); }
		void CollectRayCandidates(const Vector3& origin, const Vector3& dir, std::vector<std::shared_ptr<GameObject>>& out) const;
		void MultipleSelection(const Frustum frustum, std::vector<std::shared_ptr<GameObject>>& out) const;


	private:
		friend class GameObject;

		void QueueDestroy(std::shared_ptr<GameObject> gameObject);
		void ProcessDestroyQueue();
		void FlushOctree();
		void SyncOctree(const std::shared_ptr<GameObject>& go);
		void Unregister(const std::shared_ptr<GameObject>& go);

		template<class T>
		void ForEachRoot(T&& t) const;

	public:
		std::string scenePath;
		bool useOctree = true;
		bool drawOctree = false;
		Octree::Stats cullStats;
		uint32_t cullableObjects = 0;

	private:
		uint64_t id = 0;
		std::string name = "";
		std::unordered_map<uint64_t, std::shared_ptr<GameObject>> gameObjects; //map of game objects
		std::vector<std::shared_ptr<GameObject>> gameObjectsToInitialize;
		std::vector<std::shared_ptr<GameObject>> destroyQueue;
		std::unordered_set<std::shared_ptr<GameObject>> octreeDirtyGO;

		DrawMode drawMode = TEXTURED;

		std::vector<std::shared_ptr<GameObject>> cameras;
		bool newCamera = false;
		bool octreeDirty = true;

		std::vector<std::shared_ptr<GameObject>> dynamicObjects;
		Octree octree;
		AABB aabb;
	};

	template<class T>
	inline std::shared_ptr<T> Scene::FindAnyObjectByType(bool findInactive) const
	{
		static_assert(std::is_base_of_v<Component, T>, "T must derive from Component");

		for (const auto& g : gameObjects)
		{
			std::shared_ptr<T> component = g.second->GetComponent<T>();

			if (component)
			{
				if ((!g.second->active || !component->active) && !findInactive) continue;
				return component;
			}
		}

		return nullptr;
	}

	template<class T>
	inline std::vector<std::shared_ptr<T>> Scene::FindAnyObjectsByType(bool findInactive) const
	{
		static_assert(std::is_base_of_v<Component, T>, "T must derive from Component");

		std::vector<std::shared_ptr<T>> result;

		for (const auto& g : gameObjects)
		{
			std::shared_ptr<T> component = g.second->GetComponent<T>();

			if (component)
			{
				if ((!g.second->active || !component->active) && !findInactive) continue;
				result.push_back(component);
			}
		}

		return result;
	}

	template<class T>
	void Scene::ForEachRoot(T&& t) const
	{
		std::vector<std::shared_ptr<GameObject>> roots;
		roots.reserve(gameObjects.size());
		for (const auto& [id, go] : gameObjects)
			if (!go->GetParent()) roots.push_back(go);

		for (auto& go : roots) t(go);
	}

	template<class T>
	void Scene::ForEachActive(T&& t) const
	{
		std::function<void(const std::shared_ptr<GameObject>&)> visit = [&](const std::shared_ptr<GameObject>& go) {
			if (!go->IsActive()) return;
			t(go);
			for (const auto& child : go->GetChildren()) visit(child.second);
			};
		ForEachRoot(visit);
	}
}