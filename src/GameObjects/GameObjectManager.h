#pragma once

#include "GameObject.h"
#include "Camera/CameraComponent.h"

#include <SDL3/SDL.h>
#include <list>
#include <memory>

class GameObjectManager
{
public:
	bool Awake();

	bool Start();

	bool Update(float dt);

	bool Draw(const glm::mat4& view, const glm::mat4& projection);

	bool CleanUp();

	// Additional methods
	void AddGameObject(std::shared_ptr<GameObject> gameObject);
	void DestroyGameObject(std::shared_ptr<GameObject> gameObject);

	// Returns the first active object whose CameraComponent is enabled
	CameraComponent* GetMainCamera();

public:
	std::list<std::shared_ptr<GameObject>> gameObjectList;
};