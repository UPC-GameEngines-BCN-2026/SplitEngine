#include "SceneManager.h"
#include <Geometry/ModelImporter.h>
#include <Components/Mesh.h>
#include "Components/CameraComponent.h"
#include <Components/MeshRenderer.h>
#include <GameObject/GameObject.h>
#include <Utility/Json.h>
#include <PrintLog/Log.h>
#include <Interfaces/Engine.h>
#include <Math/Vector3.h>
#include <Math/Quaternion.h>
#include "Utility/SelectionManager.h"
#include <Components/MaterialComponent.h>
#include <set>
#include <queue>

using json = nlohmann::json;

SceneManager::SceneManager() {}

// Game loop
bool SceneManager::Init()
{
	/*LoadPredefinedScene();
	if (LoadSceneJSON(sceneSaveFile, true)) activeScene->Init();*/
	return true;
}

void SceneManager::Start()
{
	if (Get().activeScene) Get().activeScene->Start();
}

void SceneManager::PreUpdate(float dt)
{
	if (Get().activeScene) Get().activeScene->PreUpdate(dt);
}

void SceneManager::Update(float dt)
{
	if (Get().activeScene) Get().activeScene->Update(dt);
}

void SceneManager::PostUpdate(float dt)
{
	if (Get().activeScene) Get().activeScene->PostUpdate(dt);
	if (Input::SaveEngineKey() && !SaveActiveScene()) LOG_ERROR("Could not save the current scene");
}

void SceneManager::Render(const Matrix4x4& view, const Matrix4x4& projection, const std::shared_ptr <Frustum> frustum)
{
	if (Get().activeScene) Get().activeScene->Render(view, projection);
}

void SceneManager::PickingPhase() {
	if (Get().activeScene) {
		if (!Input::GetKey(SDL_SCANCODE_LCTRL)) SelectionManager::Get().ClearSelection();
	}	
}

bool SceneManager::SaveActiveScene()
{
	auto& sceneFile = Get().GetActiveScene()->scenePath;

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

	LOG("Scene saved without errors at: ", sceneFile);
	return true;
}

bool SceneManager::LoadInitialScene()
{
	if (LoadSceneJSON(sceneSaveFile, true)) activeScene->Init();
	return true;
}

bool SceneManager::LoadSceneJSON(const char* sceneFile, bool first)
{
	// Temporal
	//if (first) return true;

	if (!Json::Exists(sceneFile)) return false;

	std::ifstream inFile(sceneFile);
	json j = json::parse(inFile, nullptr, false);

	if (j.is_discarded()) return false;

	if (auto prevScene = Get().GetActiveScene()) prevScene->Destroy();

	auto scene = std::make_shared<Scene>(j["scene"]["name"], j["scene"]["id"]);
	scene->scenePath = sceneFile;

	Get().AddScene(scene);
	Get().ChangeCurrentScene(scene->GetId());

	CreateParentBeforeChilds(j);
	activeScene = Get().GetActiveScene();

	return true;
}

void SceneManager::CreateParentBeforeChilds(const json& j)
{
	if (!j.contains("scene") || !j["scene"].contains("gameObjects")) return;
	const auto& objects = j["scene"]["gameObjects"];

	std::unordered_set<uint64_t> ids;
	for (const auto& o : objects) ids.insert(o["id"].get<uint64_t>());

	std::unordered_map<uint64_t, std::vector<size_t>> children;
	std::queue<size_t> ready;

	for (size_t i = 0; i < objects.size(); ++i)
	{
		uint64_t parent = objects[i].value("parent", 0ull);
		if (parent == 0 || !ids.count(parent)) ready.push(i);
		else children[parent].push_back(i);
	}

	while (!ready.empty())
	{
		size_t i = ready.front(); 
		ready.pop();
		GameObject::CreateObjectsJSON(objects[i]);
		for (size_t c : children[objects[i]["id"].get<uint64_t>()]) 
			ready.push(c);
	}
}

void SceneManager::LoadPredefinedScene()
{
	auto& scene = std::make_shared<Scene>();
	scene->scenePath = sceneSaveFile;
	Get().AddScene(scene);
	Get().ChangeCurrentScene(scene->GetId());

	auto cameraGO = GameObject::Initialize("MainCamera");
	cameraGO->transform->localPosition = { 0.0f, 1.0f, 10.0f };
	cameraGO->AddComponent<CameraComponent>();

	auto model = GameObject::Initialize("Street environment");
	auto renderer = model->AddComponent<MeshRenderer>();
	renderer->AddModel("Assets/Meshes/Street/Street environment_V02.fbx");

	activeScene = Get().GetActiveScene();
}

std::shared_ptr<GameObject> SceneManager::InstantiateNodeGameObject(const std::shared_ptr<Model>& model, const ModelNode& node, std::shared_ptr<GameObject> parent)
{
	auto go = GameObject::Initialize(node.name, parent);

	Vector3 position, scale;
	Quaternion rotation;
	node.transform.Decompose(position, rotation, scale);

	go->transform->localPosition = position;
	go->transform->localScale = scale;
	go->transform->SetLocalRotation(rotation);

	if (!node.meshIndices.empty())
	{
		auto renderer = go->AddComponent<MeshRenderer>();
		for (auto index : node.meshIndices)
		{
			if (index >= 0 && index < model->meshes.size())
			{
				renderer->meshes.push_back(model->meshes[index]);
				go->AddComponent(renderer->meshes.back());
			}
		}
		renderer->materials = model->materials;

		std::set<int> used;
		for (auto& mesh : renderer->meshes)
		{
			const int materialIndex = mesh->GetMaterialIndex();
			if (materialIndex >= 0 && materialIndex < (int)renderer->materials.size()) used.insert(materialIndex);
		}

		for (int i : used)
			go->AddComponent<MaterialComponent>(renderer->materials[i], i);
	}

	for (const auto& childNode : node.children)
		auto childGO = InstantiateNodeGameObject(model, childNode, go);

	return go;
}


std::shared_ptr<GameObject> SceneManager::InstantiateModel(const std::shared_ptr<Model>& model)
{
	if (!model) return nullptr;
	MaterialManager::Get().BindModelMaterials(model, MaterialManager::ModelMaterialsFolder(model->path));
	return InstantiateNodeGameObject(model, model->node);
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
	if (Get().LoadSceneJSON(path.string().c_str(), false)) Get().activeScene->Init();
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