#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>

#include "Scene.h"
#include "Utility/SelectionManager.h"
#include <GameObject/GameObject.h>
#include "Interfaces/Module.h"

#include "imgui.h"

class SceneManager : public Module
{
public:
	static SceneManager& Get() { return *Instance; }

	SceneManager();
	~SceneManager();

	// Game loop
	bool Init() override;
	void Start() override;
	void PreUpdate(float dt) override;
	void Update(float dt) override;
	void PostUpdate(float dt) override;
	void Render(const Matrix4x4& view, const Matrix4x4& projection, const std::shared_ptr <Frustum> frustum = nullptr) override;
	void Enable() override;
	void Disable() override;
	void Destroy() override;

	// Static functions
	static void AddScene(std::shared_ptr<Scene> scene) 		{ Get().AddSceneByScene(scene); }
	static void DeleteScene(std::shared_ptr<Scene> scene) 	{ Get().DeleteSceneByScene(scene); }
	static void DeleteScene(uint64_t sceneID) 				{ Get().DeleteSceneById(sceneID); }

	// Search
	static std::shared_ptr<Scene> FindSceneById(uint64_t sceneID) 					{ return Get().FindSceneByTheId(sceneID); }
	static std::shared_ptr<Scene> FindSceneByName(const std::string& name) 			{ return Get().FindSceneByTheName(name); }
	static const std::unordered_map<uint64_t, std::shared_ptr<Scene>>& GetScenes() 	{ return Get().GetAllScenes(); }

	// Active Scene
	static void ChangeActiveScene(fs::path path);
	static void ChangeActiveScene(std::shared_ptr<Scene> scene) { Get().ChangeCurrentScene(scene); }
	static void ChangeActiveScene(uint64_t sceneID) 			{ Get().ChangeCurrentScene(sceneID); }
	static std::shared_ptr<Scene> GetActiveScene() 				{ return Get().GetCurrentScene(); }

	static std::shared_ptr<GameObject> InstantiateNodeGameObject(const std::shared_ptr<Model>& model, const ModelNode& node, std::shared_ptr<GameObject> parent = nullptr);
	static std::shared_ptr<GameObject> InstantiateModel(const std::shared_ptr<Model>& model);

	bool LoadInitialScene();

private:
	SceneManager(const SceneManager&) = delete;
	SceneManager& operator=(const SceneManager&) = delete;

	inline static SceneManager* Instance = nullptr;

	void AddSceneByScene(std::shared_ptr<Scene> scene);
	void DeleteSceneByScene(std::shared_ptr<Scene> scene);
	void DeleteSceneById(uint64_t sceneID);

	std::shared_ptr<Scene> FindSceneByTheId(uint64_t sceneID) const;
	std::shared_ptr<Scene> FindSceneByTheName(const std::string& sceneName) const;
	const std::unordered_map<uint64_t, std::shared_ptr<Scene>>& GetAllScenes() const;
	void ChangeCurrentScene(std::shared_ptr<Scene> scene);
	void ChangeCurrentScene(uint64_t sceneID);
	std::shared_ptr<Scene> GetCurrentScene() const;

	void PickingPhase(); //clicking on the scene

	// To save the gameObjects of the active scene
	bool SaveActiveScene();
	bool LoadSceneJSON(const char* sceneFile, bool first);

	void CreateParentBeforeChilds(const json& j);
	void LoadPredefinedScene(); // Temporal function

private:
	std::shared_ptr<Scene> activeScene;
	std::unordered_map<uint64_t, std::shared_ptr<Scene>> scenes;

	const char* sceneSaveFile = "Assets/NewScene.scene";
};