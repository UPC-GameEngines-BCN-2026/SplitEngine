#include "Scene.h"

#include <algorithm>
#include <functional>

#include "Utility/ID.h"
#include "Utility/SelectionManager.h"
#include <Components/Mesh.h>
#include <PrintLog/Log.h>
#include <Utility/MainThread.h>
#include "Components/MeshRenderer.h"
#include "Camera/Frustum.h"
#include <Utility/Gizmos.h>
#include "SceneManager.h"
#include <Components/SpriteRenderer.h>
#include <Modules/RenderModule.h>
#include <Utility/Timer.h>

// Constructor
Scene::Scene() : id(ID::GetID()), name("New Scene") {}
Scene::Scene(std::string name, int id) : name(std::move(name)) 
{
	this->id = id == -1 ? ID::GetID() : id;
}

Scene::~Scene() {  }

// Identity
uint64_t Scene::GetId() const			 { return id; }
std::string Scene::GetName() const		 { return name; }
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

	Timer aabbTimer = Timer();
	CreateSceneAABB();
	LOG("AABB Timer: ", aabbTimer.ReadMSec(), "ms");

	Timer otTimer = Timer();
	CreateSceneOctree();
	LOG("Octree Timer: ", otTimer.ReadMSec(), "ms");
}

void Scene::PreUpdate(float dt)
{
	MainThread::Process();
	InitializePending();

	if (octreeDirty) { RefreshOctreeAABB(); octreeDirty = false; }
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
	ProcessDestroyQueue();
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
	Gizmos::End();
}

// GameObjects management
void Scene::AddGameObject(std::shared_ptr<GameObject> gameObject)
{
	if (!gameObject || gameObjects.find(gameObject->GetId()) != gameObjects.end()) return;
	gameObject->scene = this;
	gameObjects.emplace(gameObject->GetId(), gameObject);
	gameObjectsToInitialize.push_back(gameObject);

	SelectionManager::Get().parentObjects.push_back(std::make_pair(gameObject->GetId(), gameObject));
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
			octree.Insert(o);
			o->Init();
			octreeDirty = true;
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
			octreeDirty = true;
		}
	}
}

void Scene::Unregister(const std::shared_ptr<GameObject>& go)
{
	for (auto& [id, child] : go->GetChildren()) Unregister(child);
	SelectionManager::Get().RemoveGameObject(go->GetId());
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
	if (frustum) octree.UpdateObjectsVisibility(frustum);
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

void Scene::SetDrawMode(DrawMode drawMode)
{
	bool wasWireframe	= this->drawMode == DrawMode::WIREFRAME;
	bool wasCheckers	= this->drawMode == DrawMode::CHECKERS;
	bool isWireframe	= drawMode == DrawMode::WIREFRAME;
	bool isCheckers		= drawMode == DrawMode::CHECKERS;
	this->drawMode		= drawMode;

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

void Scene::RefreshOctreeAABB() {
	CreateSceneAABB();
	CreateSceneOctree();
}

void Scene::CreateSceneAABB() {
	Vector3 v;

	float bbMinX = 0, bbMinY = 0, bbMinZ = 0, bbMaxX = 0, bbMaxY = 0, bbMaxZ = 0; //asumes the scene overlaps with point 0,0,0 at some point (could be changed)
	for (const auto& o : gameObjects)
	{
		if (o.second->GetBodyType() == BodyType::STATIC) {
			std::vector<Vector3> mm;
			if (auto* mr = o.second->TryGetComponent<MeshRenderer>()) mm = mr->GetAABBsMinMax();
			else if (auto* sr = o.second->TryGetComponent<SpriteRenderer>()) mm = sr->GetAABBsMinMax();
			else continue;

			for (const Vector3& p : mm)
			{
				bbMinX = std::min(bbMinX, p.x); bbMaxX = std::max(bbMaxX, p.x);
				bbMinY = std::min(bbMinY, p.y); bbMaxY = std::max(bbMaxY, p.y);
				bbMinZ = std::min(bbMinZ, p.z); bbMaxZ = std::max(bbMaxZ, p.z);
			}
		}
	}
	std::vector<Vector3> bVertices(8);

	bVertices[0] = Vector3(bbMinX, bbMinY, bbMinZ);
	bVertices[1] = Vector3(bbMaxX, bbMinY, bbMinZ);
	bVertices[2] = Vector3(bbMaxX, bbMaxY, bbMinZ);
	bVertices[3] = Vector3(bbMinX, bbMaxY, bbMinZ);
	bVertices[4] = Vector3(bbMinX, bbMinY, bbMaxZ);
	bVertices[5] = Vector3(bbMaxX, bbMinY, bbMaxZ);
	bVertices[6] = Vector3(bbMaxX, bbMaxY, bbMaxZ);
	bVertices[7] = Vector3(bbMinX, bbMaxY, bbMaxZ);

	aabb.SetVertices(bVertices);
}

void Scene::CreateSceneOctree() {
	octree = Octree(aabb);
	for (auto& o : gameObjects)
	{
		if (o.second->GetBodyType() == BodyType::STATIC) {
			octree.Insert(o.second);
		}
	}
}