#pragma once

#include "Component/Component.h"
#include "Transform.h"
#include <unordered_map>
#include <unordered_set>

class GameObject : public IGameLoop {
public:
	GameObject(std::shared_ptr<GameObject> parent = nullptr);
	GameObject(std::string name, std::shared_ptr<GameObject> parent = nullptr);
	GameObject(Transform transform, std::shared_ptr<GameObject> parent = nullptr);
	GameObject(std::string name, Transform transform, std::shared_ptr<GameObject> parent = nullptr);
	~GameObject();

	virtual void Init() override;
	virtual void Start() override;
	virtual void PreUpdate(float dt) override;
	virtual void Update(float dt) override;
	virtual void PostUpdate(float dt) override;
	virtual void Render() override;
	virtual void Enable() override;
	virtual void Disable() override;
	virtual void Destroy() override;

	void SetTransform(Transform transform);
	Transform& GetTransform() const;

	void SetParent(std::shared_ptr<GameObject> parent);
	std::shared_ptr<GameObject> GetParent() const;
	std::unordered_map<uint64_t, std::shared_ptr<GameObject>> GetChildren() const;

	std::shared_ptr<GameObject> AddChild(std::shared_ptr<GameObject> gameObject);
	std::shared_ptr<GameObject> AddChildren(std::list<std::shared_ptr<GameObject>> gameObjects);
	void DeleteChild(uint64_t id);
	std::shared_ptr<GameObject> RemoveChild(uint64_t id);
	void DeleteChildren(std::unordered_set<uint64_t> ids);
	std::unordered_map<uint64_t, std::shared_ptr<GameObject>> RemoveChildren(std::unordered_set<uint64_t> ids);

	std::unordered_map<uint64_t, std::shared_ptr<Component>> GetComponents() const;
	template<class T>
	std::unordered_map<uint64_t, std::shared_ptr<T>> GetComponents() const;
	std::unordered_map<uint64_t, std::shared_ptr<Component>> GetComponents(ComponentType type) const;
	
	template<class T>
	std::shared_ptr<T> GetComponent() const; // WARNING: only gets the first instance of component of the specified type
	std::shared_ptr<Component> GetComponent(ComponentType type) const; // WARNING: only gets the first instance of component of the specified type
	std::shared_ptr<Component> GetComponent(uint64_t id) const;
	
	template<class T, class... Args>
	std::shared_ptr<T> AddComponent(Args&&... args);
	std::shared_ptr<Component> AddComponent(std::shared_ptr<Component> component);
	
	template<class T>
	void DeleteComponents();
	void DeleteComponents(ComponentType type);
	void DeleteComponent(uint64_t id);

	bool IsActive() const;
	uint64_t GetId() const;
	std::string GetName() const;
	void SetName(std::string name);

private:
	uint64_t id;
	std::string name;
	Transform transform;
	std::shared_ptr<GameObject> parent;
	std::unordered_map<uint64_t, std::shared_ptr<GameObject>> children;
	std::unordered_map<uint64_t, std::shared_ptr<Component>> components;
	bool active = true;
};