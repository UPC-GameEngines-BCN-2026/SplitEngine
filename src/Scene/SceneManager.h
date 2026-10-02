#pragma once

#include <unordered_map>
#include "Scene.h"

class SceneManager : public IGameLoop
{
public:
	static SceneManager& Get()
	{
		static SceneManager Instance;
		return Instance;
	};

	SceneManager();
	~SceneManager();

	SceneManager(const SceneManager&) = delete;
	SceneManager& operator=(const SceneManager&) = delete;

	void Init() override;
	void Start() override;
	void PreUpdate(float dt) override;
	void Update(float dt) override;
	void PostUpdate(float dt) override;
	void Render(const glm::mat4& view, const glm::mat4& projection) override;
	void Enable() override;
	void Disable() override;
	void Destroy() override;

	static void AddScene(std::shared_ptr<Scene> scene)		{ return Get().AddSceneByScene(scene); };
	static void DeleteScene(std::shared_ptr<Scene> scene)	{ return Get().DeleteSceneByScene(scene); };
	static void DeleteScene(uint64_t sceneID)				{ return Get().DeleteSceneById(sceneID); };

	static std::shared_ptr<Scene> FindSceneById(uint64_t sceneID)			{ return Get().FindSceneByTheId(sceneID); }
	static std::shared_ptr<Scene> GetActiveScene(std::string sceneName)		{ return Get().FindSceneByTheName(sceneName); }
	static std::unordered_map<uint64_t, std::shared_ptr<Scene>> GetScenes() { return Get().GetAllScenes(); }
	static void ChangeActiveScene(std::shared_ptr<Scene> scene)				{ return Get().ChangeCurrentScene(scene); }
	static void ChangeActiveScene(uint64_t sceneID)							{ return Get().ChangeCurrentScene(sceneID); }
	static std::shared_ptr<Scene> GetActiveScene()							{ return Get().GetCurrentScene(); }

private:
	void AddSceneByScene(std::shared_ptr<Scene> scene);
	void DeleteSceneByScene(std::shared_ptr<Scene> scene);
	void DeleteSceneById(uint64_t sceneID);

	std::shared_ptr<Scene> FindSceneByTheId(uint64_t sceneID);
	std::shared_ptr<Scene> FindSceneByTheName(std::string sceneName);
	std::unordered_map<uint64_t, std::shared_ptr<Scene>> GetAllScenes();
	void ChangeCurrentScene(std::shared_ptr<Scene> scene);
	void ChangeCurrentScene(uint64_t sceneID);
	std::shared_ptr<Scene> GetCurrentScene();

private:
	std::shared_ptr<Scene> activeScene;
	std::unordered_map<uint64_t, std::shared_ptr<Scene>> scenes;
};