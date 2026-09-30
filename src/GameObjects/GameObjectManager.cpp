#include "GameObjectManager.h"
#include "Cube.h"

GameObjectManager::GameObjectManager()
{

}

// Destructor
GameObjectManager::~GameObjectManager()
{
}

// Called before render is available
bool GameObjectManager::Awake()
{
	bool ret = true;

	for (const auto gameObject : gameObjectList)
	{
		if (gameObject->active == false) continue;
		ret = gameObject->Awake();
	}

	return ret;

}

bool GameObjectManager::Start() {

	bool ret = true;

	

	return ret;
}

// Called before quitting
bool GameObjectManager::CleanUp()
{
	bool ret = true;

	for (const auto gameObject : gameObjectList)
	{
		if (gameObject->active == false) continue;
		ret = gameObject->CleanUp();
	}

	gameObjectList.clear();

	return ret;
}

void GameObjectManager::DestroyGameObject(std::shared_ptr<GameObject> gameObject)
{
	gameObject->CleanUp();
	gameObjectList.remove(gameObject);
}

void GameObjectManager::AddGameObject(std::shared_ptr<GameObject> gameObject)
{
	if (gameObject != nullptr) gameObjectList.push_back(gameObject);
}

bool GameObjectManager::Update(float dt, glm::mat4 projectionMatrix, glm::mat4 viewMatrix)
{
	bool ret = true;
	for (const auto gameObject : gameObjectList)
	{
		if (gameObject->active == false) continue;
		ret = gameObject->Update(dt,projectionMatrix, viewMatrix);
	}
	return ret;
}

bool GameObjectManager::Draw(float dt)
{
	bool ret = true;
	for (const auto gameObject : gameObjectList)
	{
		if (gameObject->active == false) continue;
		ret = gameObject->Draw(dt);
	}
	return ret;
}