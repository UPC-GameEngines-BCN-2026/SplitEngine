#include "SceneManager.h"

SceneManager::SceneManager() {
	scenes = std::unordered_map<uint64_t, std::shared_ptr<Scene>>();
}

SceneManager::~SceneManager() {
	Destroy();
}

void SceneManager::Init() {
	activeScene->Init();
}

void SceneManager::Start() {
	activeScene->Start();
}

void SceneManager::PreUpdate(float dt) {
	activeScene->PreUpdate(dt);
}

void SceneManager::Update(float dt) {
	activeScene->Update(dt);
}

void SceneManager::PostUpdate(float dt) {
	activeScene->PostUpdate(dt);
}

void SceneManager::Render(const glm::mat4& view, const glm::mat4& projection) {
	activeScene->Render(view, projection);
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

void SceneManager::DeleteScene(uint64_t id) {
	scenes.erase(id);
}

std::shared_ptr<Scene> SceneManager::FindSceneById(uint64_t id) {
	return scenes[id];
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

void SceneManager::ChangeActiveScene(uint64_t id) {
	activeScene = scenes[id];
}

std::shared_ptr<Scene> SceneManager::GetActiveScene() {
	return activeScene;
}