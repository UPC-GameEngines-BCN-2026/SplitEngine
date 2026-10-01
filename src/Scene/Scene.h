#pragma once

#include <string>
#include <unordered_map>

#include "GameObjects/GameObjectManager.h"
#include "Interfaces/IGameLoop.h"
#include "Utility/ID.h"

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
	void Render() override;
	void Enable() override;
	void Disable() override;
	void Destroy() override;
	void AddGameObject(std::shared_ptr<GameObject> gameObject);
	void DeleteGameObject(std::shared_ptr<GameObject> gameObject);
	void DeleteGameObject(uint64_t id);
	std::shared_ptr<GameObject> FindGameObjectById(uint64_t id);
	std::shared_ptr<GameObject> FindGameObjectsByName(std::string name);
	std::unordered_map<uint64_t, std::shared_ptr<GameObject>> GetGameObjects();

private:
	uint64_t id = 0;
	std::string name = "";
	std::unordered_map<uint64_t, std::shared_ptr<GameObject>> gameObjects;
};