#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>

#include "Scene.h"
#include <Modules/Module.h>
#include <GameObject/GameObject.h>
#include <Components/MeshRenderer.h>

#include "imgui.h"

namespace Engine
{
	enum class GameState { Edit, Play, Pause };
	enum class StateRequest { None, Play, TogglePause, Stop };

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
		static void AddScene(std::shared_ptr<Scene> scene);
		static void DeleteScene(std::shared_ptr<Scene> scene);
		static void DeleteScene(uint64_t sceneID);

		static GameState GetState() { return Get().state; }
		static void RequestPlay() { Get().request = StateRequest::Play; }
		static void RequestPause() { Get().request = StateRequest::TogglePause; }
		static void RequestStop() { Get().request = StateRequest::Stop; }

		// Search
		static std::shared_ptr<Scene> FindSceneById(uint64_t sceneID);
		static std::shared_ptr<Scene> FindSceneByName(const std::string& name);
		static const std::unordered_map<uint64_t, std::shared_ptr<Scene>>& GetScenes() { return Get().scenes; }

		// Active Scene
		static void ChangeActiveScene(fs::path path);
		static void ChangeActiveScene(std::shared_ptr<Scene> scene);
		static void ChangeActiveScene(uint64_t sceneID);
		static std::shared_ptr<Scene> GetActiveScene() { return Get().activeScene; }

		static void AttachNodeMeshes(const std::shared_ptr<Model>& model, const ModelNode& node, const std::shared_ptr<GameObject>& go, MeshRenderer& renderer);
		static std::shared_ptr<GameObject> InstantiateNodeGameObject(const std::shared_ptr<Model>& model, const ModelNode& node, std::shared_ptr<GameObject> parent = nullptr);
		static std::shared_ptr<GameObject> InstantiateModel(const std::shared_ptr<Model>& model);

		void SetNextFrame();
		bool LoadInitialScene();

	private:
		SceneManager(const SceneManager&) = delete;
		SceneManager& operator=(const SceneManager&) = delete;

		inline static SceneManager* Instance = nullptr;

		void PickingPhase(); //clicking on the scene

		// To save the gameObjects of the active scene
		bool SaveActiveScene() const;

		void ApplyStateRequest();
		void EnterPlay();
		void ExitPlay();
		json SerializeScene(const Scene& scene) const;
		bool LoadSceneFromJson(const json& j, const std::string& path);
		bool LoadSceneJSON(const char* sceneFile);

		void CreateParentBeforeChilds(const json& j);
		void LoadPredefinedScene(); // Temporal function

	public:
		bool nextFrame = false;

	private:
		std::shared_ptr<Scene> activeScene;
		std::unordered_map<uint64_t, std::shared_ptr<Scene>> scenes;

		GameState state = GameState::Edit;
		StateRequest request = StateRequest::None;
		json playSnapshot;
		std::vector<uint64_t> selectionBeforePlay;

		const char* sceneSaveFile = "Assets/NewScene.scene";
	};
}