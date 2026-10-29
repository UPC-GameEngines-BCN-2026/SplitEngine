#include "SceneManager.h"
#include <Engine/Geometry/ModelImporter.h>
#include <Engine/Geometry/Mesh.h>
#include "Engine/Components/CameraComponent.h"
#include <Engine/Components/MeshRenderer.h>
#include <Engine/GameObject/GameObject.h>
#include <Engine/Utility/Json.h>
#include <Engine/PrintLog/Log.h>
#include <Engine/Interfaces/Engine.h>

using json = nlohmann::json;

SceneManager::SceneManager()
{
	sceneSaveFile = "Data/SceneFile.json";
}

// Game loop
bool SceneManager::Init()
{
	LoadPredefinedScene();
	if (LoadSceneJSON(sceneSaveFile, true)) activeScene->Init();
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
	if (Input::SaveEngineKey() && !SaveActiveScene(sceneSaveFile)) LOG_ERROR("Could not save the current scene");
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

bool SceneManager::SaveActiveScene(const char* sceneFile)
{
	LOG(sceneFile);
	LOG(Get().activeScene->scenePath);
	if (Get().activeScene && Get().activeScene->scenePath != "")
		sceneFile = Get().activeScene->scenePath;

	json j;
	j["scene"];
	j["scene"]["name"] = Get().GetActiveScene()->GetName();
	j["scene"]["id"] = Get().GetActiveScene()->GetId();

	j["scene"]["gameObjects"] = json::array();
	for (auto& g : Get().GetActiveScene()->GetGameObjects())
		j["scene"]["gameObjects"].push_back(g.second->SaveObjectsJSON());

	std::ofstream outFile(sceneFile, std::ofstream::trunc);
	if (!outFile.good()) return false;
	outFile << j.dump(3);

	LOG("Scene saved without errors");
	return true;
}

bool SceneManager::LoadSceneJSON(const char* sceneFile, bool first)
{
	if (first) return true;

	//Temporal until load scene from json works fine with the newest way to create & load materials
	if (!Json::Exists(sceneFile)) return false;

	std::ifstream inFile(sceneFile);
	json j = json::parse(inFile, nullptr, false);

	if (j.is_discarded()) return false;

	Get().GetActiveScene()->Destroy();

	auto& scene = std::make_shared<Scene>(j["scene"]["name"], j["scene"]["id"]);
	scene->scenePath = sceneFile;

	Get().AddScene(scene);
	Get().ChangeCurrentScene(scene->GetId());

	for (auto& oj : j["scene"]["gameObjects"])
		GameObject::CreateObjectsJSON(oj);

	activeScene = Get().GetActiveScene();

	return true;
}

void SceneManager::LoadPredefinedScene()
{
	auto& scene = std::make_shared<Scene>();
	Get().AddScene(scene);
	Get().ChangeCurrentScene(scene->GetId());

	// Creation of the GameObject Main Camera 
	/*auto& cameraGO = std::make_shared<GameObject>();
	cameraGO->SetName("MainCamera");
	cameraGO->transform->position = { 0.0f, 2.0f, 10.0f };
	cameraGO->AddComponent<CameraComponent>();
	Get().GetActiveScene()->AddGameObject(cameraGO);*/

	// Creation of the fbx (temporal - hardcoded)
	std::shared_ptr<Model> model = ModelImporter::Load("Assets/Meshes/BakerHouse.fbx");
	if (model && !model->meshes.empty())
	{
		auto& gameObject = std::make_shared<GameObject>();
		gameObject->SetName("Baker House");
		gameObject->transform->position = { 0.0f, 0.0f, 0.0f };
		gameObject->transform->scale = { 1.0f, 1.0f, 1.0f };
		gameObject->AddComponent<MeshRenderer>();

		auto& renderer = gameObject->GetComponent<MeshRenderer>();
		renderer->meshes = model->meshes;

		for (int i = 0; i < model->meshes.size(); ++i)
			gameObject->AddComponent(renderer->meshes[i]);

		if (model->materials.empty()) 
			renderer->materials.push_back(std::make_shared<Material>());

		else 
			for (auto& m : model->materials)
				renderer->materials.push_back(m);

		for (int i = 0; i < renderer->materials.size(); ++i)
		{
			renderer->materials[i]->Slot(TextureType::Diffuse).SetPath("Assets/Meshes/Baker_house.png");
			gameObject->AddComponent(renderer->materials[i]);
		}
		Get().GetActiveScene()->AddGameObject(gameObject);
	}
	activeScene = Get().GetActiveScene();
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

void SceneManager::ChangeActiveScene(fs::path path)
{
	Get().LoadSceneJSON(path.string().c_str(), false);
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
	SelectionManager::Get().ClearSelection();
	// Destroy the game objects of the current active scene before changing to the new scene (in-game)
	auto it = scenes.find(sceneID);
	if (it == scenes.end()) return;
	activeScene = it->second;
}

std::shared_ptr<Scene> SceneManager::GetCurrentScene() const
{
	return activeScene;
}