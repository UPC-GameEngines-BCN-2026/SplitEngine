#pragma once

#include <string>

#include "GameObjects/GameObjectManager.h"
#include "Interfaces/IGameLoop.h"
#include "Utility/ID.h"

class Scene : public IGameLoop
{
public:
	Scene(std::string name);
	~Scene();

	uint64_t GetId();
	std::string GetName();
	void SetName(std::string name);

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
	std::list<std::shared_ptr<GameObject>> GetGameObjects();

private:
	uint64_t id = 0;
	std::string name = "";
	std::shared_ptr<GameObjectManager> gameObjectManager; // replace by std::unordered_map<uint64_t, <std::shared_ptr<GameObject>>
};