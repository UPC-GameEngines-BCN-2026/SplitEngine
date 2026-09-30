#include "Scene.h"

Scene::Scene(std::string name) : name(name) {
	id = ID::GetID();
	gameObjectManager = std::make_shared<GameObjectManager>();
}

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
	
}

void Scene::Start() {

}

void Scene::PreUpdate() {

}

void Scene::Update() {

}

void Scene::PostUpdate() {

}

void Scene::Render() {

}

void Scene::Enable() {

}

void Scene::Disable() {

}

void Scene::Destroy() {

}

void Scene::AddGameObject(std::shared_ptr<GameObject> gameObject) {
	gameObjectManager->AddGameObject(gameObject);
}

void Scene::DeleteGameObject(std::shared_ptr<GameObject> gameObject) {
	gameObjectManager->DestroyGameObject(gameObject);
}

void Scene::DeleteGameObject(uint64_t id) {
	
}

std::shared_ptr<GameObject> Scene::FindGameObjectById(uint64_t id) {
	
}

std::shared_ptr<GameObject> Scene::FindGameObjectsByName(std::string name) {
	
}

std::list<std::shared_ptr<GameObject>> Scene::GetGameObjects() {
	return gameObjectManager->gameObjectList;
}