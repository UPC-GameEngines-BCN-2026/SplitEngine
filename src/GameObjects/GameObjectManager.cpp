//#include "GameObjectManager.h"
//#include "Cube.h"
//
//// Called before render is available
//bool GameObjectManager::Awake()
//{
//	bool ret = true;
//
//	for (const auto& gameObject : gameObjectList)
//	{
//		if (gameObject->active == false) continue;
//		ret = gameObject->Awake() && ret;
//	}
//
//	return ret;
//
//}
//
//// Called in the first frame
//bool GameObjectManager::Start() 
//{
//
//	bool ret = true;
//
//	for (const auto& gameObject : gameObjectList)
//	{
//		if (gameObject->active == false) continue;
//		ret = gameObject->Start() && ret;
//	}
//
//	return ret;
//}
//
//// Called every frame
//bool GameObjectManager::Update(float dt)
//{
//	bool ret = true;
//	for (const auto& gameObject : gameObjectList)
//	{
//		if (gameObject->active == false) continue;
//		ret = gameObject->Update(dt) && ret;
//	}
//	return ret;
//}
//
//// Draw every active Game Object
//bool GameObjectManager::Draw(const glm::mat4& view, const glm::mat4& projection)
//{
//	bool ret = true;
//	for (const auto& gameObject : gameObjectList)
//	{
//		if (gameObject->active == false) continue;
//		ret = gameObject->Draw(view, projection) && ret;
//	}
//	return ret;
//}
//
//// Called before quitting
//bool GameObjectManager::CleanUp()
//{
//	bool ret = true;
//
//	for (const auto& gameObject : gameObjectList)
//	{
//		ret = gameObject->CleanUp() && ret;
//	}
//
//	gameObjectList.clear();
//
//	return ret;
//}
//
//void GameObjectManager::AddGameObject(std::shared_ptr<GameObject> gameObject)
//{
//	if (gameObject != nullptr) gameObjectList.push_back(gameObject);
//}
//
//void GameObjectManager::DestroyGameObject(std::shared_ptr<GameObject> gameObject)
//{
//	if (gameObject == nullptr) return;
//
//	gameObject->CleanUp();
//	gameObjectList.remove(gameObject);
//}
//
//GameObject* GameObjectManager::Find(std::string objectName)
//{
//	for (auto& g : gameObjectList)
//		if (g->name == objectName)
//			return static_cast<GameObject*>(g.get());
//	return nullptr;
//}
//
//CameraComponent* GameObjectManager::GetMainCamera()
//{
//	for (const auto& gameObject : gameObjectList)
//	{
//		if (!gameObject->active) continue;
//		CameraComponent* camera = gameObject->GetComponent<CameraComponent>();
//		if (camera && camera->enabled) return camera;
//	}
//	return nullptr;
//}