#include "SceneManager.h"
#include <Geometry/Model.h>
#include <Geometry/Mesh.h>
#include "Components/CameraComponent.h"
#include <Components/MeshRenderer.h>
#include <GameObject/GameObject.h>
#include <Utility/Json.h>
#include <Input/Input.h>
#include <PrintLog/Log.h>
#include <Math/Vector3.h>
#include <Math/Quaternion.h>
#include "Utility/SelectionManager.h"
#include <Components/MaterialComponent.h>
#include <Time/Time.h>
#include <Time/Timer.h>
#include <set>
#include <queue>
#include <Components/ScriptComponent.h>

using json = nlohmann::json;

namespace Engine
{
	SceneManager::SceneManager() { Instance = this; }
	SceneManager::~SceneManager() { if (Instance == this) Instance = nullptr; }

	// Game loop
	bool SceneManager::Init()
	{
		return true;
	}

	void SceneManager::Start()
	{
		Timer timer = Timer();
		if (activeScene) activeScene->Start();
		LOG("Scene Manager Start Timer: ", timer.ReadSec(), "s");
	}

	void SceneManager::PreUpdate(float dt)
	{
		ApplyStateRequest();
		if (activeScene) activeScene->PreUpdate(dt);
	}

	void SceneManager::Update(float dt)
	{
		if (activeScene) activeScene->Update(dt);
	}

	void SceneManager::PostUpdate(float dt)
	{
		if (activeScene) activeScene->PostUpdate(dt);
		if (state == GameState::Edit && Input::SaveEngineKey() && !SaveActiveScene()) LOG_ERROR("Could not save the current scene");
		if (nextFrame) nextFrame = false;
	}

	void SceneManager::Render(const Matrix4x4& view, const Matrix4x4& projection, const std::shared_ptr <Frustum> frustum)
	{
		if (activeScene) activeScene->Render(view, projection, frustum);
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
		if (Get().LoadSceneJSON(path.string().c_str()))
		{
			GetActiveScene()->Init();
			GetActiveScene()->Start();
		}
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

	bool SceneManager::SaveActiveScene() const
	{
		if (state == GameState::Play)
		{
			LOG_WARNING("CANNOT SAVE SCENE WHILE IN PLAY MODE");
			return true;
		}
		const auto& sceneFile = GetActiveScene()->scenePath;

		json j;
		j["scene"]["name"] = GetActiveScene()->GetName();
		j["scene"]["id"] = GetActiveScene()->GetId();

		j["scene"]["gameObjects"] = json::array();

		for (const auto& go : GetActiveScene()->GetObjectsInHierarchyOrder())
			j["scene"]["gameObjects"].push_back(go->SaveObjectsJSON());

		std::ofstream outFile(sceneFile, std::ofstream::trunc);
		if (!outFile.good()) return false;
		outFile << j.dump(3);

		LOG("Scene saved without errors at: ", sceneFile);
		return true;
	}

	void SceneManager::ApplyStateRequest()
	{
		switch (request)
		{
		case StateRequest::Play:
			if (state == GameState::Edit) EnterPlay();
			break;
		case StateRequest::TogglePause:
			if (state == GameState::Play)		{ state = GameState::Pause; Time::paused = true; }
			else if (state == GameState::Pause) { state = GameState::Play;  Time::paused = false; }
			break;
		case StateRequest::Stop:
			if (state != GameState::Edit) ExitPlay();
			break;
		default:
			break;
		}
		request = StateRequest::None;
	}

	void SceneManager::EnterPlay()
	{
		if (!activeScene) return;

		activeScene->InitializePending();
		playSnapshot = SerializeScene(*activeScene);

		selectionBeforePlay.clear();
		for (const auto& go : SelectionManager::Get().GetSelection())
			selectionBeforePlay.push_back(go->GetId());

		state = GameState::Play;
		Time::paused = false;
		Time::ResetGameClock(true);

		activeScene->Init();
		activeScene->Start();
		LOG("Entering Play Mode");
	}

	void SceneManager::ExitPlay()
	{
		state = GameState::Edit;
		Time::paused = true;
		Time::ResetGameClock(false);
		Time::SetTimeScale(1.0f);

		if (!activeScene) return;

		ScriptComponent::ReleaseAllInstances();

		const std::string path = activeScene->scenePath;
		if (LoadSceneFromJson(playSnapshot, path))
		{
			activeScene->Init();
			activeScene->Start();
		}
		playSnapshot = json();

		auto& selection = SelectionManager::Get();
		selection.ClearSelection();
		for (uint64_t id : selectionBeforePlay)
			if (auto go = activeScene->FindGameObjectById(id)) selection.Select(go);
		LOG("Exiting Play Mode");
	}

	void SceneManager::SetNextFrame()
	{
		if (state == GameState::Edit) return;
		if (state == GameState::Play) RequestPause();
		nextFrame = true;
		Time::RequestStep();
	}

	bool SceneManager::LoadInitialScene()
	{
		if (LoadSceneJSON(sceneSaveFile)) activeScene->Init();
		return true;
	}

	json SceneManager::SerializeScene(const Scene& scene) const
	{
		std::vector<std::shared_ptr<GameObject>> roots;
		for (const auto& [id, go] : scene.GetGameObjects())
			if (!go->GetParent()) roots.push_back(go);
		std::sort(roots.begin(), roots.end(), [](const auto& a, const auto& b) { return a->GetId() < b->GetId(); });

		json objects = json::array();
		std::function<void(const std::shared_ptr<GameObject>&)> save = [&](const std::shared_ptr<GameObject>& go)
			{
				objects.push_back(go->SaveObjectsJSON());
				for (const auto& [id, child] : go->GetChildren()) save(child);
			};
		for (auto& root : roots) save(root);

		json j;
		j["scene"]["name"] = scene.GetName();
		j["scene"]["id"] = scene.GetId();
		j["scene"]["gameObjects"] = objects;
		return j;
	}

	bool SceneManager::LoadSceneFromJson(const json& j, const std::string& path)
	{
		if (auto prevScene = GetActiveScene()) DeleteScene(prevScene);

		auto scene = std::make_shared<Scene>(j["scene"]["name"], j["scene"]["id"]);
		scene->scenePath = path;

		AddScene(scene);
		ChangeActiveScene(scene->GetId());
		CreateParentBeforeChilds(j);
		return true;
	}

	bool SceneManager::LoadSceneJSON(const char* sceneFile)
	{
		if (!Json::Exists(sceneFile)) return false;

		std::ifstream inFile(sceneFile);
		json j = json::parse(inFile, nullptr, false);
		if (j.is_discarded()) return false;

		return LoadSceneFromJson(j, sceneFile);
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
		cameraGO->transform->localPosition = { 0.0f, 1.0f, 100.0f };
		cameraGO->AddComponent<CameraComponent>();

		auto model = GameObject::Initialize("Street environment");
		auto renderer = model->AddComponent<MeshRenderer>();
		renderer->AddModel("Assets/Meshes/Street/Street environment_V01.fbx");
	}

	void SceneManager::AttachNodeMeshes(const std::shared_ptr<Model>& model, const ModelNode& node, const std::shared_ptr<GameObject>& go, MeshRenderer& renderer)
	{
		std::vector<std::shared_ptr<Mesh>> found;
		for (int index : node.meshIndices)
			if (index >= 0 && index < (int)model->meshes.size()) found.push_back(model->meshes[index]);

		auto materialOf = [&](const Mesh& mesh) -> std::shared_ptr<Material> {
			const int i = mesh.GetMaterialIndex();
			return (i >= 0 && i < (int)model->materials.size()) ? model->materials[i] : nullptr;
		};

		if (found.size() == 1)
		{
			renderer.SetMesh(found[0], materialOf(*found[0]));
			return;
		}

		for (const auto& mesh : found)
		{
			auto child = GameObject::Initialize(mesh->GetName(), go);
			child->AddComponent<MeshRenderer>()->SetMesh(mesh, materialOf(*mesh));
			renderer.AddImportedRoot(child);
		}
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
			AttachNodeMeshes(model, node, go, *renderer);
		}

		for (const auto& childNode : node.children)
			InstantiateNodeGameObject(model, childNode, go);

		return go;
	}

	std::shared_ptr<GameObject> SceneManager::InstantiateModel(const std::shared_ptr<Model>& model)
	{
		if (!model) return nullptr;
		MaterialManager::Get().BindModelMaterials(model, MaterialManager::ModelMaterialsFolder(model->GetPath()));
		return InstantiateNodeGameObject(model, model->node);
	}

	void SceneManager::PickingPhase() {
		if (activeScene) {
			if (!Input::GetKey(SDL_SCANCODE_LCTRL)) SelectionManager::Get().ClearSelection();
		}
	}
}