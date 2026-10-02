#pragma once

#include <unordered_map>
#include "Scene.h"

class SceneManager : public IGameLoop
{
public:
	SceneManager();
	~SceneManager();
	void Init() override;
	void Start() override;
	void PreUpdate(float dt) override;
	void Update(float dt) override;
	void PostUpdate(float dt) override;
	void Render(const glm::mat4& view, const glm::mat4& projection) override;
	void Enable() override;
	void Disable() override;
	void Destroy() override;
	void AddScene(std::shared_ptr<Scene> scene);
	void DeleteScene(std::shared_ptr<Scene> scene);
	void DeleteScene(uint64_t sceneID);
	std::shared_ptr<Scene> FindSceneById(uint64_t sceneID);
	std::shared_ptr<Scene> FindScenesByName(std::string sceneName);
	std::unordered_map<uint64_t, std::shared_ptr<Scene>> GetScenes();
	void ChangeActiveScene(std::shared_ptr<Scene> scene);
	void ChangeActiveScene(uint64_t sceneID);
	std::shared_ptr<Scene> GetActiveScene();

private:
	std::shared_ptr<Scene> activeScene;
	std::unordered_map<uint64_t, std::shared_ptr<Scene>> scenes;
};