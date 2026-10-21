#include "Scene.h"

#include "Utility/ID.h"
#include "Components/CameraComponent.h"
#include "Utility/SelectionManager.h"
#include <Geometry/Mesh.h>
#include <PrintLog/Log.h>
#include <Utility/MainThread.h>
#include "Components/MeshRenderer.h"

// Constructor
Scene::Scene() : id(ID::GetID()), name("New Scene") {}
Scene::Scene(std::string name, int id) : name(std::move(name)) 
{
	if (id == -1) id = ID::GetID();
}

Scene::~Scene() {}

// Identity
uint64_t Scene::GetId() const			 { return id; }
std::string Scene::GetName() const		 { return name; }
void Scene::SetName(std::string newName) { if (!newName.empty()) name = std::move(newName); }

// Game loop
bool Scene::Init()
{
	for (auto& o : gameObjects) if (o.second->IsActive()) o.second->Init();
	return true;
}

void Scene::Start()
{
	for (auto& o : gameObjects) if (o.second->IsActive()) o.second->Start();
	gameObjectsToInitialize.clear();
}

void Scene::PreUpdate(float dt)
{
	MainThread::Process();
	if (!gameObjectsToInitialize.empty())
	{
		for (auto& o : gameObjectsToInitialize) if (o->IsActive()) o->Init();
		gameObjectsToInitialize.clear();
	}
	for (auto& o : gameObjects) if (o.second->IsActive()) o.second->PreUpdate(dt);
}

void Scene::Update(float dt)
{
	for (auto& o : gameObjects) if (o.second->IsActive()) o.second->Update(dt);
}

void Scene::PostUpdate(float dt)
{
	for (auto& o : gameObjects) if (o.second->IsActive()) o.second->PostUpdate(dt);

	DestroyQueue();
}

void Scene::Render(const Matrix4x4& view, const Matrix4x4& projection)
{
	for (auto& o : gameObjects) if (o.second->IsActive()) o.second->Render(view, projection);
	const auto& selection = SelectionManager::Get().GetSelection();
	for (const auto& o : selection)
	{
		if (o->IsActive() && o->GetComponent<MeshRenderer>() != NULL)o->GetComponent<MeshRenderer>()->RenderWireframe(view, projection);
	}
}

void Scene::Enable()
{
	for (auto& o : gameObjects) o.second->Enable();
}

void Scene::Disable()
{
	for (auto& o : gameObjects) o.second->Disable();
}

void Scene::Destroy()
{
	for (auto& o : gameObjects) o.second->Destroy();
	gameObjects.clear();
	destroyQueue.clear();
}

// GameObjects management
void Scene::AddGameObject(std::shared_ptr<GameObject> gameObject)
{
	if (!gameObject) return;
	gameObjects.push_back(std::make_pair(gameObject->GetId(), gameObject));
	Selected s = { gameObject->GetId(), gameObject->name.data(), false };
	SelectionManager::Get().objectIDs.push_back(s);

	gameObjectsToInitialize.push_back(gameObject);
}

void Scene::DeleteGameObject(std::shared_ptr<GameObject> gameObject)
{
	if (gameObject) DeleteGameObject(gameObject->GetId());
	//falta borrarlo del selection manager
}

void Scene::DeleteGameObject(uint64_t id)
{
	uint64_t i = Find(id);
	if (i == -1) return;

	auto gameObject = gameObjects[i].second;	// Copy the shared_ptr to keep it alive until Destroy() is called
	gameObjects.erase(gameObjects.begin() + i);
	gameObject->Destroy();
}

void Scene::QueueDestroy(std::shared_ptr<GameObject> gameObject)
{
	if (gameObject) destroyQueue.push_back(std::move(gameObject));
}

void Scene::DestroyQueue()
{
	if (destroyQueue.empty()) return;

	auto pending = std::move(destroyQueue);
	destroyQueue.clear();

	for (auto& go : pending)
	{
		if (go->IsDestroyed()) continue;

		if (auto parent = go->GetParent()) parent->DeleteChild(go->GetId());
		else DeleteGameObject(go->GetId());
	}
}

// Search
std::shared_ptr<GameObject> Scene::FindGameObjectById(uint64_t id) const
{
	uint64_t i = Find(id);
	if (i != -1) return gameObjects[i].second;

	for (const auto& o : gameObjects)
		if (auto found = o.second->FindChildById(id)) return found;
	return nullptr;
}

std::shared_ptr<GameObject> Scene::Find(const std::string& name) const
{
	for (const auto& o : gameObjects)
	{
		if (o.second->GetName() == name) return o.second;
		if (auto found = o.second->FindChildByName(name)) return found;
	}
	return nullptr;
}

const std::vector<std::pair<uint64_t, std::shared_ptr<GameObject>>>& Scene::GetGameObjects() const
{
	return gameObjects;
}

void Scene::DeleteSelectedObject(uint64_t id)
{
	auto& gameObject = FindGameObjectById(id);
	if (!gameObject || gameObject->IsPendingDestroy() || gameObject->IsDestroyed()) return;

	SelectionManager::Get().DeleteGameObject(gameObject->GetId());

	DeleteGameObject(id);

	GameObject::Delete(gameObject);
}

void Scene::ClearSelected() {
	for (const auto& o : gameObjects)
	{
		o.second->SetSelected(false);
	}
}

uint64_t Scene::Find(uint64_t id) const {
	for (int i = 0; i < gameObjects.size(); ++i)
		if (gameObjects[i].first == id) return i;
	return -1;	
}