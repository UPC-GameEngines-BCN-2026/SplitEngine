#pragma once

#include <SDL3/SDL.h>
#include <list>
#include "GameObject.h"
#include <memory>

class GameObjectManager
{
public:

	GameObjectManager();

	virtual ~GameObjectManager();

	bool Awake();

	bool Start();

	bool Update(float dt, glm::mat4 projectionMatrix, glm::mat4 viewMatrix);

	bool Draw(float dt);

	bool CleanUp();

	// Additional methods
	void DestroyGameObject(std::shared_ptr<GameObject> gameObject);

	void AddGameObject(std::shared_ptr<GameObject> gameObject);

public:

	std::list<std::shared_ptr<GameObject>> gameObjectList;

};