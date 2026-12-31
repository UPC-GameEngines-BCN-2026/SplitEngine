#include "Scene.h"

#include <algorithm>
#include <functional>

#include "Utility/ID.h"
#include "Utility/SelectionManager.h"
#include <Geometry/Mesh.h>
#include <PrintLog/Log.h>
#include <Utility/MainThread.h>
#include "Components/MeshRenderer.h"
#include "Camera/Frustum.h"
#include <Utility/Gizmos.h>
#include "SceneManager.h"
#include <Components/SpriteRenderer.h>
#include <Modules/RenderModule.h>
#include <Time/Timer.h>

namespace Engine
{
	namespace
	{
		void AppendSubtree(const std::shared_ptr<GameObject>& go, std::vector<std::shared_ptr<GameObject>>& out)
		{
			if (!go || go->IsPendingDestroy()) return;

			out.push_back(go);
			for (const auto& [id, child] : go->GetChildren()) AppendSubtree(child, out);
		}
	}

	// Constructor
	Scene::Scene() : id(ID::GetID()), name("New Scene") {}
	Scene::Scene(std::string name, int id) : name(std::move(name))
	{
		this->id = id == -1 ? ID::GetID() : id;
	}

	Scene::~Scene() {}

	// Identity
	uint64_t Scene::GetId() const { return id; }
	std::string Scene::GetName() const { return name; }
	void Scene::SetName(std::string newName) { if (!newName.empty()) name = std::move(newName); }

	// Game loop
	bool Scene::Init()
	{
		if (scenePath.empty()) scenePath = "Assets/SceneFile.scene";

		ForEachRoot([&](auto& go) { if (go->IsActive()) go->Init(); });
		gameObjectsToInitialize.clear();
		return true;
	}

	void Scene::Start()
	{
		Timer ojTimer = Timer();
		ForEachRoot([&](auto& go) { if (go->IsActive()) go->Start(); });
		gameObjectsToInitialize.clear();
		LOG("GameObjects Start Timer: ", ojTimer.ReadMSec(), "ms");

		Timer octreeTimer = Timer();
		RefreshOctreeAABB();
		LOG("AABB Timer: ", octreeTimer.ReadMSec(), "ms");
	}

	void Scene::PreUpdate(float dt)
	{
		MainThread::Process();
		InitializePending();

		FlushOctree();
		if (SceneManager::GetState() == GameState::Play || SceneManager::Get().nextFrame)
			ForEachRoot([&](auto& go) { if (go->IsActive()) go->PreUpdate(dt); });
	}

	void Scene::Update(float dt)
	{
		if (SceneManager::GetState() == GameState::Play || SceneManager::Get().nextFrame)
			ForEachRoot([&](auto& go) { if (go->IsActive()) go->Update(dt); });
	}

	void Scene::PostUpdate(float dt)
	{
		if (SceneManager::GetState() == GameState::Play || SceneManager::Get().nextFrame)
			ForEachRoot([&](auto& go) { if (go->IsActive()) go->PostUpdate(dt); });

		ForEachRoot([](auto& go) { go->ApplyPending(); });
		if (SceneManager::GetState() == GameState::Play || SceneManager::Get().nextFrame)
		{
			for (auto& go : dynamicObjects)
			{
				if (auto* mr = go->TryGetComponent<MeshRenderer>())   mr->UpdateAABB();
				else if (auto* sr = go->TryGetComponent<SpriteRenderer>()) sr->UpdateAABB();
			}
		}
		ProcessDestroyQueue();
		FlushOctree();
	}

	void Scene::Render(const Matrix4x4& view, const Matrix4x4& projection, const std::shared_ptr<Frustum> frustum)
	{
		RenderModule::Get().RenderScene(*this, view, projection, frustum);
	}

	void Scene::Enable()
	{
		ForEachRoot([&](auto& go) { go->Enable(); });
	}

	void Scene::Disable()
	{
		ForEachRoot([&](auto& go) { go->Disable(); });
	}

	void Scene::Destroy()
	{
		for (auto& o : gameObjects)
		{
			SelectionManager::Get().RemoveGameObject(o.second->GetId());
			o.second->Destroy();
		}
		gameObjects.clear();
		destroyQueue.clear();
		octree.Clear();
		dynamicObjects.clear();
		octreeDirtyGO.clear();
		octreeDirty = true;
	}

	void Scene::DrawGizmos()
	{
		Gizmos::Begin();
		const auto& selection = SelectionManager::Get().GetSelection();

		std::function<void(const std::shared_ptr<GameObject>&)> draw =
			[&](const std::shared_ptr<GameObject>& go)
			{
				if (!go->active) return;
				const bool selected = std::find(selection.begin(), selection.end(), go) != selection.end();

				for (auto& [id, component] : go->GetComponents())
				{
					Gizmos::color = Color::white;
					Gizmos::matrix = Matrix4x4::identity;
					component->OnDrawGizmos();
					if (selected)
					{
						Gizmos::color = Color::white;
						Gizmos::matrix = Matrix4x4::identity;
						component->OnDrawGizmosSelected();
					}
				}
				for (const auto& child : go->GetChildren()) draw(child.second);
			};

		ForEachRoot([&](auto& go) { draw(go); });
		if (drawOctree) octree.DebugDraw();
		Gizmos::End();
	}

	// GameObjects management
	void Scene::AddGameObject(std::shared_ptr<GameObject> gameObject)
	{
		if (!gameObject || gameObjects.find(gameObject->GetId()) != gameObjects.end()) return;
		gameObject->scene = this;
		gameObjects.emplace(gameObject->GetId(), gameObject);
		gameObjectsToInitialize.push_back(gameObject);

		if (!gameObject->GetParent()) SelectionManager::Get().parentObjects.push_back(std::make_pair(gameObject->GetId(), gameObject));
	}

	void Scene::DestroyById(uint64_t id) const
	{
		GameObject::Delete(FindGameObjectById(id));
	}

	void Scene::InitializePending()
	{
		while (!gameObjectsToInitialize.empty())
		{
			auto pending = std::move(gameObjectsToInitialize);
			gameObjectsToInitialize.clear();

			for (auto& o : pending)
			{
				if (!o->IsActive() || o->IsPendingDestroy()) continue;
				o->Init();
				MarkOctreeDirty(o);
				if (SceneManager::GetState() != GameState::Edit) o->Start();
			}
		}
	}

	void Scene::QueueDestroy(std::shared_ptr<GameObject> gameObject)
	{
		if (gameObject) destroyQueue.push_back(std::move(gameObject));
	}

	void Scene::ProcessDestroyQueue()
	{
		while (!destroyQueue.empty())
		{
			auto pending = std::move(destroyQueue);
			destroyQueue.clear();

			for (auto& go : pending)
			{
				if (!go || go->IsDestroyed()) continue;

				go->RemoveFromParent();
				Unregister(go);
				go->Destroy();
			}
		}
	}

	void Scene::Unregister(const std::shared_ptr<GameObject>& go)
	{
		for (auto& [id, child] : go->GetChildren()) Unregister(child);
		SelectionManager::Get().RemoveGameObject(go->GetId());
		octree.Remove(go);
		dynamicObjects.erase(std::remove(dynamicObjects.begin(), dynamicObjects.end(), go), dynamicObjects.end());
		octreeDirtyGO.erase(go);
		gameObjects.erase(go->GetId());
	}

	void Scene::ClearSelected()
	{
		for (const auto& o : gameObjects)
			o.second->SetSelected(false);
	}

	// Search
	std::shared_ptr<GameObject> Scene::FindGameObjectById(uint64_t id) const
	{
		auto it = gameObjects.find(id);
		return it != gameObjects.end() ? it->second : nullptr;
	}

	std::shared_ptr<GameObject> Scene::Find(const std::string& name) const
	{
		for (const auto& o : gameObjects)
			if (o.second->GetName() == name) return o.second;
		return nullptr;
	}

	const std::unordered_map<uint64_t, std::shared_ptr<GameObject>>& Scene::GetGameObjects() const
	{
		return gameObjects;
	}

	void Scene::UpdateVisibility(const std::shared_ptr<Frustum>& frustum)
	{
		if (!frustum) return;
		cullStats = {};
		cullableObjects = 0;

		ForEachActive([&](const std::shared_ptr<GameObject>& go)
			{
				if (!go->TryGetComponent<MeshRenderer>() && !go->TryGetComponent<SpriteRenderer>()) return;
				go->SetVisible(false);
				++cullableObjects;
			});

		// To check dynamic objects that are not stored in the octree
		auto visible = [&](const std::shared_ptr<GameObject>& go)
			{
				if (!go->IsActive()) return;
				Vector3 a, b;
				if (!Octree::GetWorldBounds(go, a, b)) { go->SetVisible(true); return; }
				AABB box = Octree::MakeAABB(a, b);
				++cullStats.objectTests;
				if (frustum->IsInFrustum(box)) go->SetVisible(true);
			};

		if (useOctree)
		{
			octree.UpdateObjectsVisibility(frustum, cullStats);
			for (auto& go : dynamicObjects) visible(go);
		}
		else ForEachActive([&](const std::shared_ptr<GameObject>& go)
			{
				if (go->TryGetComponent<MeshRenderer>() || go->TryGetComponent<SpriteRenderer>()) visible(go);
			});
	}

	const std::unordered_map<uint64_t, std::shared_ptr<GameObject>> Scene::GetAllGameObjects(std::unordered_map<uint64_t, std::shared_ptr<GameObject>> objects) const
	{
		std::unordered_map<uint64_t, std::shared_ptr<GameObject>> allGameObjects;
		if (objects.empty()) objects = gameObjects;
		for (auto& [id, go] : objects) {
			auto& children = go->GetChildrenMap();
			if (!children.empty())
				for (auto& [idChild, child] : GetAllGameObjects(children))
					allGameObjects.emplace(idChild, child);
			allGameObjects.emplace(id, go);
		}
		return allGameObjects;
	}

	void Scene::DeleteSelectedObject(uint64_t id) const
	{
		auto& gameObject = FindGameObjectById(id);
		if (!gameObject || gameObject->IsPendingDestroy() || gameObject->IsDestroyed()) return;

		SelectionManager::Get().DeleteGameObject(gameObject->GetId());
	}

	std::vector<std::shared_ptr<GameObject>> Scene::GetObjectsInHierarchyOrder() const
	{
		std::vector<std::shared_ptr<GameObject>> roots;
		std::unordered_set<uint64_t> added;

		for (const auto& entry : SelectionManager::Get().parentObjects)
		{
			auto it = gameObjects.find(entry.first);
			if (it == gameObjects.end() || it->second->GetParent()) continue;
			if (added.insert(entry.first).second) roots.push_back(it->second);
		}

		std::vector<std::shared_ptr<GameObject>> missing;
		for (const auto& entry : gameObjects)
		{
			if (!entry.second->GetParent() && !added.count(entry.first)) missing.push_back(entry.second);
		}
		std::sort(missing.begin(), missing.end(), [](const auto& a, const auto& b) { return a->GetId() < b->GetId(); });
		roots.insert(roots.end(), missing.begin(), missing.end());

		std::vector<std::shared_ptr<GameObject>> result;
		result.reserve(gameObjects.size());
		for (const auto& root : roots) AppendSubtree(root, result);
		return result;
	}

	void Scene::SetDrawMode(DrawMode drawMode)
	{
		bool wasWireframe = this->drawMode == DrawMode::WIREFRAME;
		bool wasCheckers = this->drawMode == DrawMode::CHECKERS;
		bool isWireframe = drawMode == DrawMode::WIREFRAME;
		bool isCheckers = drawMode == DrawMode::CHECKERS;
		this->drawMode = drawMode;

		if (wasCheckers || isCheckers)
			for (auto& o : gameObjects)
				if (auto* renderer = o.second->TryGetComponent<MeshRenderer>())
					for (auto& material : renderer->materials)
						if (material) material->ToggleCheckersTexture(isCheckers);

		if (!isCheckers && (wasWireframe || isWireframe))
			for (auto& o : gameObjects)
				if (auto* renderer = o.second->TryGetComponent<MeshRenderer>())
					for (auto& material : renderer->materials)
						if (material) material->ToggleTransparentTexture(isWireframe);
	}

	void Scene::RefreshOctreeAABB()
	{
		std::vector<std::shared_ptr<GameObject>> statics;
		dynamicObjects.clear();
		Vector3 mn(FLT_MAX, FLT_MAX, FLT_MAX), mx(-FLT_MAX, -FLT_MAX, -FLT_MAX);

		ForEachActive([&](const std::shared_ptr<GameObject>& go)
			{
				if (!go->TryGetComponent<MeshRenderer>() && !go->TryGetComponent<SpriteRenderer>()) return;

				Vector3 a, b;
				if (go->GetBodyType() == BodyType::STATIC && Octree::GetWorldBounds(go, a, b))
				{
					statics.push_back(go);
					mn.x = std::min(mn.x, a.x); mn.y = std::min(mn.y, a.y); mn.z = std::min(mn.z, a.z);
					mx.x = std::max(mx.x, b.x); mx.y = std::max(mx.y, b.y); mx.z = std::max(mx.z, b.z);
				}
				else dynamicObjects.push_back(go);
			});

		if (statics.empty()) mn = mx = Vector3(0.0f, 0.0f, 0.0f);
		aabb = Octree::MakeAABB(mn, mx);
		octree = Octree(aabb);
		for (auto& go : statics) octree.Insert(go);
		octreeDirtyGO.clear();
		octreeDirty = false;
	}

	void Scene::FlushOctree()
	{
		if (octreeDirty) { RefreshOctreeAABB(); return; }
		for (const auto& go : octreeDirtyGO) SyncOctree(go);
		octreeDirtyGO.clear();
	}

	void Scene::SyncOctree(const std::shared_ptr<GameObject>& go)
	{
		dynamicObjects.erase(std::remove(dynamicObjects.begin(), dynamicObjects.end(), go), dynamicObjects.end());

		bool alive = go->scene == this && !go->IsPendingDestroy();
		for (auto p = go; alive && p; p = p->GetParent()) alive = p->IsActive();

		if (!alive || (!go->TryGetComponent<MeshRenderer>() && !go->TryGetComponent<SpriteRenderer>()))
		{
			octree.Remove(go);
			return;
		}
		if (go->GetBodyType() == BodyType::STATIC && octree.Update(go)) return;

		octree.Remove(go);
		dynamicObjects.push_back(go);
	}

	void Scene::CollectRayCandidates(const Vector3& origin, const Vector3& dir, std::vector<std::shared_ptr<GameObject>>& out) const
	{
		if (!useOctree)
		{
			ForEachActive([&](const std::shared_ptr<GameObject>& go) { out.push_back(go); });
			return;
		}
		octree.CollectIntersectingObjectsWithRay(origin, dir, out);
		out.insert(out.end(), dynamicObjects.begin(), dynamicObjects.end());
	}
	void Scene::MultipleSelection(const Frustum frustum, std::vector<std::shared_ptr<GameObject>>& out) const
	{
		if (!useOctree)
		{
			ForEachActive([&](const std::shared_ptr<GameObject>& go) { out.push_back(go); });
			return;
		}
		octree.CollectObjectsInsideFrustum(frustum, out); 
		out.insert(out.end(), dynamicObjects.begin(), dynamicObjects.end());
	}
}