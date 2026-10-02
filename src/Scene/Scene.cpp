#include "Scene.h"

#include "Utility/ID.h"
#include "Components/CameraComponent.h"

Scene::Scene() : name("New Scene") { id = ID::GetID(); }

Scene::Scene(std::string name) : name(name) { id = ID::GetID(); }

Scene::~Scene() {

}

uint64_t Scene::GetId() {
	return id;
}

std::string Scene::GetName() {
	return name;
}

void Scene::SetName(std::string name) {
	if (name.size() > 0) this->name = name;
}

void Scene::Init() {
	for (auto& o : gameObjects) if (o.second->IsActive()) o.second->Init();
}

void Scene::Start() {
	for (auto& o : gameObjects) if (o.second->IsActive()) o.second->Start();
}

void Scene::PreUpdate(float dt) {
	for (auto& o : gameObjects) if (o.second->IsActive()) o.second->PreUpdate(dt);
}

void Scene::Update(float dt) {
	for (auto& o : gameObjects) if (o.second->IsActive()) o.second->Update(dt);
}

void Scene::PostUpdate(float dt) {
	for (auto& o : gameObjects) if (o.second->IsActive()) o.second->PostUpdate(dt);
}

void Scene::Render(const glm::mat4& view, const glm::mat4& projection) {
	for (auto& o : gameObjects) if (o.second->IsActive()) o.second->Render(view, projection);
}

void Scene::Enable() {
	for (auto& o : gameObjects) o.second->Enable();
}

void Scene::Disable() {
	for (auto& o : gameObjects) o.second->Disable();
}

void Scene::Destroy() {
	for (auto& o : gameObjects) o.second->Destroy();
	gameObjects.clear();
}

void Scene::AddGameObject(std::shared_ptr<GameObject> gameObject) {
	gameObjects.emplace(gameObject->GetId(), gameObject);
}

void Scene::DeleteGameObject(std::shared_ptr<GameObject> gameObject) {
	gameObjects.erase(gameObject->GetId());
}

void Scene::DeleteGameObject(uint64_t id) {
	gameObjects.erase(id);
}

std::shared_ptr<GameObject> Scene::FindGameObjectById(uint64_t id) {
	return gameObjects[id];
}

std::shared_ptr<GameObject> Scene::FindGameObjectsByName(std::string name) {
	for (auto& o : gameObjects) if (o.second->GetName() == name) return o.second;
}

std::unordered_map<uint64_t, std::shared_ptr<GameObject>> Scene::GetGameObjects() {
	return gameObjects;
}

std::shared_ptr<CameraComponent> Scene::GetMainCamera() {
	for (const auto& o : gameObjects)
	{
		const auto& gameObject = o.second;
		if (!gameObject->IsActive()) continue;
		std::shared_ptr<CameraComponent> camera = gameObject->GetComponent<CameraComponent>();
		if (camera && camera->IsActive()) return camera;
	}
	return nullptr;
}