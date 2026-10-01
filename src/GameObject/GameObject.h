#pragma once

#include "Component/Component.h"
#include "Transform.h"
#include <unordered_map>

class GameObject : public IGameLoop {
public:
	GameObject();
	GameObject(std::string name);
	GameObject(Transform transform);
	GameObject(std::string name, Transform transform);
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

	Transform& GetTransform() const;
	void SetTransform(Transform transform) const;
	std::shared_ptr<GameObject> GetParent() const;
	std::unordered_map<uint64_t, std::shared_ptr<GameObject>> GetChildren() const;

	std::unordered_map<uint64_t, std::shared_ptr<Component>> GetComponents() const;
	template<class T>
	std::unordered_map<uint64_t, std::shared_ptr<Component>> GetComponents() const;
	std::unordered_map<uint64_t, std::shared_ptr<Component>> GetComponents(ComponentType type) const;
	
	template<class T>
	std::shared_ptr<T> GetComponent() const; // WARNING: only gets the first instance of component of the specified type
	std::shared_ptr<Component> GetComponent(ComponentType type) const; // WARNING: only gets the first instance of component of the specified type
	std::shared_ptr<Component> GetComponent(uint64_t id) const;
	
	template<class T, class... Args>
	std::shared_ptr<T> AddComponent(Args&&... args) const;
	
	template<class T>
	void DeleteComponents() const;
	void DeleteComponents(ComponentType type) const;
	void DeleteComponent(uint64_t id) const;

	bool IsActive() const;
	uint64_t GetId() const;
	std::string GetName() const;

private:
	uint64_t id;
	std::string name;
	Transform transform;
	std::shared_ptr<GameObject> parent;
	std::unordered_map<uint64_t, std::shared_ptr<GameObject>> children;
	std::unordered_map<uint64_t, std::shared_ptr<Component>> components;
	bool active = true;
};