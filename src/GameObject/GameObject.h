#pragma once

#include "Component/Component.h"
#include "Components/Transform.h"
#include <unordered_map>
#include <unordered_set>
#include <type_traits>

#define PI 3.1415926535

class GameObject : public IGameLoop, std::enable_shared_from_this<GameObject> {
public:
	static GameObject& Get()
	{
		static GameObject Instance;
		return Instance;
	};

	// Makes so only one GameObject can be created
	GameObject(const GameObject&) = delete;
	GameObject& operator=(const GameObject&) = delete;

	GameObject(std::shared_ptr<GameObject> parent = nullptr);
	GameObject(std::string name, std::shared_ptr<GameObject> parent = nullptr);
	GameObject(Transform transform, std::shared_ptr<GameObject> parent = nullptr);
	GameObject(std::string name, Transform transform, std::shared_ptr<GameObject> parent = nullptr);
	//~GameObject();

	virtual void Init() override;
	virtual void Start() override;
	virtual void PreUpdate(float dt) override;
	virtual void Update(float dt) override;
	virtual void PostUpdate(float dt) override;
	virtual void Render(const glm::mat4& view, const glm::mat4& projection) override;
	virtual void Enable() override;
	virtual void Disable() override;
	virtual void Destroy() override;

	template<class T>
	static std::shared_ptr<T> GetComponent() { return GameObject::Get().GetComponentOld<T>(); };
	std::shared_ptr<Component> GetComponent(uint64_t id) { return GameObject::Get().GetComponentOld<Component>(); };

	void SetTransform(Transform transform);
	Transform& GetTransform();

	void SetParent(std::shared_ptr<GameObject> parent);
	std::shared_ptr<GameObject> GetParent() const;
	std::unordered_map<uint64_t, std::shared_ptr<GameObject>> GetChildren() const;
	std::unordered_map<uint64_t, std::shared_ptr<GameObject>> GetChildren(std::unordered_set<uint64_t> ids);
	std::shared_ptr<GameObject> GetChild(uint64_t id);

	void AddChild(std::shared_ptr<GameObject> gameObject);
	void AddChildren(std::list<std::shared_ptr<GameObject>> gameObjects);
	void DeleteChild(uint64_t id);
	std::shared_ptr<GameObject> RemoveChild(uint64_t id);
	void DeleteChildren(std::unordered_set<uint64_t> ids);
	std::unordered_map<uint64_t, std::shared_ptr<GameObject>> RemoveChildren(std::unordered_set<uint64_t> ids);

	std::unordered_map<uint64_t, std::shared_ptr<Component>> GetComponents() const;
	std::unordered_map<uint64_t, std::shared_ptr<Component>> GetComponents(std::unordered_set<uint64_t> ids);
	template<class T>
	std::unordered_map<uint64_t, std::shared_ptr<T>> GetComponents() const;
	
	template<class T>
	std::shared_ptr<T> GetComponentOld() const; // WARNING: only gets the first instance of component of the specified type
	std::shared_ptr<Component> GetComponentOld(uint64_t id);
	
	template<class T, class... Args>
	std::shared_ptr<T> AddComponent(Args&&... args);
	template<class T>
	std::shared_ptr<T> AddComponent(std::shared_ptr<T> component);
	
	void DeleteComponents(std::unordered_set<uint64_t> ids);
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

#include <memory>

template<class T, class... Args>
std::shared_ptr<T> GameObject::AddComponent(Args&&... args)
{
	static_assert(std::is_base_of_v<Component, T>, "T must derive from Component");

	auto comp = std::make_shared<T>(std::forward<Args>(args)...);
	components.emplace(comp->GetId(), comp);
	//comp->SetParent(shared_from_this());  // throws exception due to circular dependencies (possible fix with weak_ptr)
	return comp;
}

template<class T>
std::shared_ptr<T> GameObject::AddComponent(std::shared_ptr<T> component)
{
	static_assert(std::is_base_of_v<Component, T>, "T must derive from Component");

	components.emplace(component->GetId(), component);
	//component->SetParent(shared_from_this()); // throws exception due to circular dependencies (possible fix with weak_ptr)
}

template<class T>
std::shared_ptr<T> GameObject::GetComponentOld() const
{
	static_assert(std::is_base_of_v<Component, T>, "T must derive from Component");

	for (auto& c : components) {
		if (auto casted = std::static_pointer_cast<T>(c.second))
			return casted;
	}
	return nullptr;
}

template<class T>
std::unordered_map<uint64_t, std::shared_ptr<T>> GameObject::GetComponents() const
{
	static_assert(std::is_base_of_v<Component, T>, "T must derive from Component");

	std::unordered_map<uint64_t, std::shared_ptr<T>> result;
	for (auto& c : components) {
		if (auto casted = std::static_pointer_cast<T>(c.second))
			result.emplace(c.first, std::move(casted));
	}
	return result;
}