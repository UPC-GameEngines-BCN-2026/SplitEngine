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
#include <Components/MaterialComponent.h>
#include <set>
#include <queue>

using json = nlohmann::json;

SceneManager::SceneManager() { Instance = this; }
SceneManager::~SceneManager() { if (Instance == this) Instance = nullptr; }

// Game loop
bool SceneManager::Init()
{
	/*LoadPredefinedScene();
	if (LoadSceneJSON(sceneSaveFile)) activeScene->Init();*/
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
	if (Input::SaveEngineKey() && !SaveActiveScene()) LOG_ERROR("Could not save the current scene");
}

void SceneManager::Render(const Matrix4x4& view, const Matrix4x4& projection, const std::shared_ptr <Frustum> frustum)
{
	if (activeScene) activeScene->Render(view, projection);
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

void SceneManager::AddScene(std::shared_ptr<Scene> scene)
{
	if (!scene) return;
	Get().scenes.emplace(scene->GetId(), scene);
}

void SceneManager::DeleteScene(std::shared_ptr<Scene> scene)
{
	if (scene) DeleteScene(scene->GetId());
}

void SceneManager::DeleteScene(uint64_t sceneID)
{
	auto& self = Get();

	auto it = self.scenes.find(sceneID);
	if (it == self.scenes.end()) return;

	auto scene = it->second;
	self.scenes.erase(it);

	if (self.activeScene == scene) self.activeScene.reset();
	scene->Destroy();
}

std::shared_ptr<Scene> SceneManager::FindSceneById(uint64_t sceneID)
{
	const auto& scenes = Get().scenes;
	auto it = scenes.find(sceneID);
	return it != scenes.end() ? it->second : nullptr;
}

std::shared_ptr<Scene> SceneManager::FindSceneByName(const std::string& sceneName)
{
	for (const auto& s : Get().scenes)
		if (s.second->GetName() == sceneName)
			return s.second;
	return nullptr;
}

void SceneManager::ChangeActiveScene(fs::path path)
{
	if (Get().LoadSceneJSON(path.string().c_str())) Get().activeScene->Init();
}

void SceneManager::ChangeActiveScene(std::shared_ptr<Scene> scene)
{
	if (!scene) return;

	auto& self = Get();
	self.scenes.try_emplace(scene->GetId(), scene);
	self.activeScene = scene;
}

void SceneManager::ChangeActiveScene(uint64_t sceneID)
{
	SelectionManager::Get().ClearSelection();

	auto& self = Get();
	auto it = self.scenes.find(sceneID);
	if (it == self.scenes.end()) return;
	self.activeScene = it->second;
}

bool SceneManager::SaveActiveScene()
{
	const auto& sceneFile = GetActiveScene()->scenePath;

	json j;
	j["scene"]["name"] = GetActiveScene()->GetName();
	j["scene"]["id"] = GetActiveScene()->GetId();

	j["scene"]["gameObjects"] = json::array();

	for (auto& g : GetActiveScene()->GetGameObjects())
		j["scene"]["gameObjects"].push_back(g.second->SaveObjectsJSON());

	std::ofstream outFile(sceneFile, std::ofstream::trunc);
	if (!outFile.good()) return false;
	outFile << j.dump(3);

	LOG("Scene saved without errors at: ", sceneFile);
	return true;
}

bool SceneManager::LoadInitialScene()
{
	if (LoadSceneJSON(sceneSaveFile)) activeScene->Init();
	return true;
}

bool SceneManager::LoadSceneJSON(const char* sceneFile)
{
	if (!Json::Exists(sceneFile)) return false;

	std::ifstream inFile(sceneFile);
	json j = json::parse(inFile, nullptr, false);

	if (j.is_discarded()) return false;

	if (auto previousScene = GetActiveScene()) DeleteScene(previousScene);

	auto scene = std::make_shared<Scene>(j["scene"]["name"], j["scene"]["id"]);
	scene->scenePath = sceneFile;

	AddScene(scene);
	ChangeActiveScene(scene->GetId());

	CreateParentBeforeChilds(j);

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
	auto scene = std::make_shared<Scene>();
	scene->scenePath = sceneSaveFile;
	AddScene(scene);
	ChangeActiveScene(scene->GetId());

	auto cameraGO = GameObject::Initialize("MainCamera");
	cameraGO->transform->localPosition = { 0.0f, 1.0f, 10.0f };
	cameraGO->AddComponent<CameraComponent>();

	auto model = GameObject::Initialize("Street environment");
	auto renderer = model->AddComponent<MeshRenderer>();
	renderer->AddModel("Assets/Meshes/Street/Street environment_V02.fbx");
}

// Instantiate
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
		InstantiateNodeGameObject(model, childNode, go);

	return go;
}

std::shared_ptr<GameObject> SceneManager::InstantiateModel(const std::shared_ptr<Model>& model)
{
	if (!model) return nullptr;
	MaterialManager::Get().BindModelMaterials(model, MaterialManager::ModelMaterialsFolder(model->path));
	return InstantiateNodeGameObject(model, model->node);
}

void SceneManager::PickingPhase() {
	if (activeScene) {
		if (!Input::GetKey(SDL_SCANCODE_LCTRL)) SelectionManager::Get().ClearSelection();
	}
}