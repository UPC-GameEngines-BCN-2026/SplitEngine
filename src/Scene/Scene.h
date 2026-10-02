#pragma once

#include <unordered_map>

#include "GameObject/GameObject.h"

class CameraComponent;

class Scene : public IGameLoop
{
public:
	Scene();
	Scene(std::string name);
	~Scene();

	uint64_t GetId();
	std::string GetName();
	void SetName(std::string name);

	void Init() override;
	void Start() override;
	void PreUpdate(float dt) override;
	void Update(float dt) override;
	void PostUpdate(float dt) override;
	void Render(const glm::mat4& view, const glm::mat4& projection) override;
	void Enable() override;
	void Disable() override;
	void Destroy() override;

	void AddGameObject(std::shared_ptr<GameObject> gameObject);
	void DeleteGameObject(std::shared_ptr<GameObject> gameObject);
	void DeleteGameObject(uint64_t id);

	std::shared_ptr<GameObject> FindGameObjectById(uint64_t id);
	std::shared_ptr<GameObject> FindGameObjectsByName(std::string name);
	std::unordered_map<uint64_t, std::shared_ptr<GameObject>> GetGameObjects();
	std::shared_ptr<CameraComponent> GetMainCamera();

private:
	uint64_t id = 0;
	std::string name = "";
	std::unordered_map<uint64_t, std::shared_ptr<GameObject>> gameObjects;
};