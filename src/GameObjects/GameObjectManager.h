//#pragma once
//
//#include "GameObject.h"
//#include "Camera/CameraComponent.h"
//
//#include <SDL3/SDL.h>
//#include <list>
//#include <memory>
//#include <string>
//#include <PrintLog/Log.h>
//
//class GameObjectManager
//{
//public:
//	bool Awake();
//
//	bool Start();
//
//	bool Update(float dt);
//
//	bool Draw(const glm::mat4& view, const glm::mat4& projection);
//
//	bool CleanUp();
//
//	// Additional methods
//	void AddGameObject(std::shared_ptr<GameObject> gameObject);
//	void DestroyGameObject(std::shared_ptr<GameObject> gameObject);
//
//	GameObject* Find(std::string objectName); 
//
//	template<typename T>
//	T* FindObjectByType(bool addInactiveObjects = false)
//	{
//		for (auto& g : gameObjectList)
//		{
//			if (!addInactiveObjects && !g->active) continue;
//			if (T* c = g->GetComponent<T>())
//				return c;
//		}
//		
//		if (!addInactiveObjects) LOG_ERROR("No active gameObject of type %s was founded", typeid(T).name());
//		else LOG_ERROR("No gameObject of type %s was founded", typeid(T).name());
//		return nullptr;
//	};
//
//	template<typename T>
//	std::vector<T*> FindObjectsByType(bool addInactiveObjects = false)
//	{
//		for (auto& g : gameObjectList)
//		{
//			std::vector<T*> vector;
//			if (!addInactiveObjects && !g->active) continue;
//			if (T* c = g->GetComponent<T>())
//				vector.push_back(c);
//			return vector;
//		}
//
//		if (!addInactiveObjects) LOG_ERROR("No active gameObject of type %s was founded", typeid(T).name());
//		else LOG_ERROR("No gameObject of type %s was founded", typeid(T).name());
//		return nullptr;
//	};
//
//	// Returns the first active object whose CameraComponent is enabled
//	CameraComponent* GetMainCamera();
//
//public:
//	std::list<std::shared_ptr<GameObject>> gameObjectList;
//};
