#include "SceneManager.h"

SceneManager::~SceneManager() {}

// Game loop
bool SceneManager::Init()
{
	if (activeScene) activeScene->Init();
	return true;
}

void SceneManager::Start()
{
	if (activeScene) activeScene->Start();
}

void SceneManager::PreUpdate(float dt)
{
	if (activeScene) activeScene->PreUpdate(dt);
}

void SceneManager::Update(float dt)
{
	if (activeScene) activeScene->Update(dt);
}

void SceneManager::PostUpdate(float dt)
{
	if (activeScene) activeScene->PostUpdate(dt);
}

void SceneManager::Render(const Matrix4x4& view, const Matrix4x4& projection)
{
	if (activeScene) activeScene->Render(view, projection);
}

void SceneManager::PickingPhase() {
	if (activeScene) {
		if (!ImGui::IsKeyDown(ImGuiKey::ImGuiKey_LeftCtrl)) SelectionManager::Get().ClearSelection();
	}	
}

void SceneManager::Enable()
{
	for (auto& s : scenes) s.second->Enable();
}

void SceneManager::Disable()
{
	for (auto& s : scenes) s.second->Disable();
}

void SceneManager::Destroy()
{
	for (auto& s : scenes) s.second->Destroy();
	scenes.clear();
	activeScene.reset();
}

// Scenes management
void SceneManager::AddSceneByScene(std::shared_ptr<Scene> scene)
{
	if (!scene) return;
	scenes.emplace(scene->GetId(), scene);
}

void SceneManager::DeleteSceneByScene(std::shared_ptr<Scene> scene)
{
	if (scene) DeleteSceneById(scene->GetId());
}

void SceneManager::DeleteSceneById(uint64_t sceneID)
{
	auto it = scenes.find(sceneID);
	if (it == scenes.end()) return;

	auto scene = it->second;	// copy the shared_ptr to keep the scene alive until Destroy() is called
	scenes.erase(it);

	if (activeScene == scene) activeScene.reset();
	scene->Destroy();
}

// Search
std::shared_ptr<Scene> SceneManager::FindSceneByTheId(uint64_t sceneID) const
{
	auto it = scenes.find(sceneID);
	return it != scenes.end() ? it->second : nullptr;
}

std::shared_ptr<Scene> SceneManager::FindSceneByTheName(const std::string& sceneName) const
{
	for (const auto& s : scenes)
		if (s.second->GetName() == sceneName)
			return s.second;
	return nullptr;
}

const std::unordered_map<uint64_t, std::shared_ptr<Scene>>& SceneManager::GetAllScenes() const
{
	return scenes;
}

// Active scene
void SceneManager::ChangeCurrentScene(std::shared_ptr<Scene> scene)
{
	if (!scene) return;
	// Destroy the game objects of the current active scene before changing to the new scene (in-game)
	scenes.try_emplace(scene->GetId(), scene);
	activeScene = scene;
}

void SceneManager::ChangeCurrentScene(uint64_t sceneID)
{
	// Destroy the game objects of the current active scene before changing to the new scene (in-game)
	auto it = scenes.find(sceneID);
	if (it == scenes.end()) return;
	activeScene = it->second;
}

std::shared_ptr<Scene> SceneManager::GetCurrentScene() const
{
	return activeScene;
}