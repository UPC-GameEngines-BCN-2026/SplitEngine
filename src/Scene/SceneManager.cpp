#include "SceneManager.h"

SceneManager::SceneManager() {
	scenes = std::unordered_map<uint64_t, std::shared_ptr<Scene>>();
}

SceneManager::~SceneManager() {
	
}

void SceneManager::Init() {
	activeScene->Init();
}

void SceneManager::Start() {
	activeScene->Start();
}

void SceneManager::PreUpdate() {
	activeScene->PreUpdate();
}

void SceneManager::Update() {
	activeScene->Update();
}

void SceneManager::PostUpdate() {
	activeScene->PostUpdate();
}

void SceneManager::Render() {
	activeScene->Render();
}

void SceneManager::Enable() {
	for (auto& s : scenes) s.second->Enable();
}

void SceneManager::Disable() {
	for (auto& s : scenes) s.second->Disable();
}

void SceneManager::Destroy() {
	for (auto& s : scenes) s.second->Destroy();
	scenes.clear();
}

void SceneManager::AddScene(std::shared_ptr<Scene> scene) {
	scenes.emplace(scene->GetId(), scene);
}

void SceneManager::DeleteScene(std::shared_ptr<Scene> scene) {
	scenes.erase(scene->GetId());
}

void SceneManager::DeleteScene(uint64_t sceneID) {
	scenes.erase(sceneID);
}

std::shared_ptr<Scene> SceneManager::FindSceneById(uint64_t sceneID) {
	return scenes[sceneID];
}

std::shared_ptr<Scene> SceneManager::FindScenesByName(std::string sceneName) {
	for (auto& s : scenes)
		if (s.second->GetName() == sceneName)
			return s.second;
}

std::unordered_map<uint64_t, std::shared_ptr<Scene>> SceneManager::GetScenes() {
	return scenes;
}

void SceneManager::ChangeActiveScene(std::shared_ptr<Scene> scene) {
	scenes.try_emplace(scene->GetId(), scene);
	activeScene = scene;
}

void SceneManager::ChangeActiveScene(uint64_t sceneID) {
	activeScene = scenes[sceneID];
}

std::shared_ptr<Scene> SceneManager::GetActiveScene() {
	return activeScene;
}