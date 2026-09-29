#pragma once

#include <string>

#include "GameObjectManager.h"
#include "Interfaces/IGameLoop.h"

class Scene : public IGameLoop
{
public:
	uint64_t id;
	std::string name;

	Scene();
	~Scene();

	void Init();
	void Start();
	void PreUpdate();
	void Update();
	void PostUpdate();
	void Render();
	void Enable();
	void Disable();
	void Destroy();
	void AddGameObject(std::shared_ptr<GameObject> gameObject);
	void DeleteGameObject(std::shared_ptr<GameObject> gameObject);
	void DeleteGameObject(uint64_t id);
	std::shared_ptr<GameObject> FindGameObjectById(uint64_t id);
	std::shared_ptr<GameObject> FindGameObjectsByName(std::string name);
	std::vector<std::shared_ptr<GameObject>> GetGameObjects();

private:
	std::shared_ptr<GameObjectManager> gameObjectManager; // replace by std::unordered_map<uint64_t, <std::shared_ptr<GameObject>>
};