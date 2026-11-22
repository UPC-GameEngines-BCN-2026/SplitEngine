#pragma once

#include <cstdint>
#include <list>
#include <memory>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <optional>

#include "Component/Component.h"
#include "Components/Transform.h"
#include <nlohmann/json.hpp>

using json = nlohmann::json;

inline constexpr double PI = 3.1415926535;

class GameObject : public Module, public std::enable_shared_from_this<GameObject>
{
public:
	// Constructor
	GameObject(uint64_t id, std::string name, Transform transform, std::shared_ptr<GameObject> parent = nullptr);

	GameObject(std::shared_ptr<GameObject> parent = nullptr);
	GameObject(std::string name, std::shared_ptr<GameObject> parent = nullptr);
	GameObject(Transform transform, std::shared_ptr<GameObject> parent = nullptr);
	GameObject(std::string name, Transform transform, std::shared_ptr<GameObject> parent = nullptr);

	virtual ~GameObject() = default;

	// Static funtions
	static std::shared_ptr<GameObject> Initialize(const std::string& name = "New object", std::shared_ptr<GameObject> parent = nullptr);
	static std::shared_ptr<GameObject> InitializeFromJson(const std::string& name = "New object", std::shared_ptr<GameObject> parent = nullptr, uint64_t id = -1);
	static std::shared_ptr<GameObject> Find(const std::string& name);
	static std::shared_ptr<GameObject> FindById(uint64_t id);

	static void CreateObjectsJSON(const json& oj);
	json SaveObjectsJSON();

	template<class T>
	static std::shared_ptr<T> FindAnyObjectByType(const bool findInactive = false);

	template<class T>
	static std::vector<std::shared_ptr<T>> FindAnyObjectsByType(const bool findInactive = false);

	static void Delete(std::shared_ptr<GameObject> gameObject);

	// Game loop
	virtual bool Init() override;
	virtual void Start() override;
	virtual void PreUpdate(float dt) override;
	virtual void Update(float dt) override;
	virtual void PostUpdate(float dt) override;
	virtual void Render(const Matrix4x4& view, const Matrix4x4& projection, const std::shared_ptr <Frustum>  frustum = nullptr) override;
	virtual void Enable() override;
	virtual void Disable() override;
	virtual void Destroy() override;

	// Hierarchy
	void SetParent(std::shared_ptr<GameObject> newParent, bool worldPositionStays = true);
	void SetParentInPosition(std::shared_ptr<GameObject> newParent, int i, bool worldPositionStays = true);
	std::shared_ptr<GameObject> GetParent() const;
	bool IsDescendantOf(const std::shared_ptr<GameObject>& other) const;

	const std::vector<std::pair<uint64_t, std::shared_ptr<GameObject>>>& GetChildren() const;
	const std::unordered_map<uint64_t, std::shared_ptr<GameObject>> GetChildrenMap() const;
	std::vector<std::pair<uint64_t, std::shared_ptr<GameObject>>> GetChildren(const std::unordered_set<uint64_t>& ids) const;
	std::shared_ptr<GameObject> GetChild(uint64_t id) const;
	int GetChildPosition(uint64_t id) const;

	void AddChild(std::shared_ptr<GameObject> go, bool worldPositionStays = true);
	void AddChildInPosition(std::shared_ptr<GameObject> go, int i, bool worldPositionStays = true);
	void AddChildren(const std::list<std::shared_ptr<GameObject>>& gameObjects);

	// Delete destroys the child
	// Remove removes it without destroying and returns it
	void DeleteChild(uint64_t id);
	void DeleteChildren(const std::unordered_set<uint64_t>& ids);
	void DeleteAllChildren() const;
	std::shared_ptr<GameObject> RemoveChild(const uint64_t id);
	std::shared_ptr<GameObject> RemoveChildInPosition(const uint64_t  i);
	std::vector<std::pair<uint64_t, std::shared_ptr<GameObject>>> RemoveChildren(const std::unordered_set<uint64_t>& ids);

	std::shared_ptr<GameObject> FindChildByName(const std::string& name) const;
	std::shared_ptr<GameObject> FindChildById(uint64_t id) const;
	bool GameObject::HasChild(uint64_t childId) const;

	// Components
	const std::unordered_map<uint64_t, std::shared_ptr<Component>>& GetComponents() const;
	const std::unordered_map<uint64_t, std::shared_ptr<Component>> GetAllComponents() const;
	std::unordered_map<uint64_t, std::shared_ptr<Component>> GetComponents(const std::unordered_set<uint64_t>& ids) const;
	std::shared_ptr<Component> GetComponent(const uint64_t id) const;

	template<class T>
	std::unordered_map<uint64_t, std::shared_ptr<T>> GetComponents() const;

	template<class T>
	std::shared_ptr<T> GetComponent() const;

	template<class T>
	T* TryGetComponent() const;
	template<class T>
	std::unordered_map<uint64_t, T*> TryGetComponents() const;

	template<class T, class... Args>
	std::shared_ptr<T> AddComponent(Args&&... args);
	template<class T>
	std::shared_ptr<T> AddComponent(std::shared_ptr<T> component);

	void AddComponents();

	void DeleteComponents(const std::unordered_set<uint64_t>& ids);
	void DeleteComponent(const uint64_t id);

	std::string GetTagName() const;
	std::string GetLayerName() const;
	
	uint64_t SetTagByName(const std::string name);
	uint64_t SetLayerByName(const std::string name);

	void SetSelected(bool b);

	bool CompareTag(const std::shared_ptr<GameObject> other) const;
	bool CanCollide(const std::shared_ptr<GameObject> other) const;

	// State and identity
	bool IsActive() const;
	bool IsPendingDestroy() const;
	bool IsDestroyed() const;
	uint64_t GetId() const;
	std::string GetName() const;
	bool GameObject::GetSelected() const;

	void SetName(std::string name);

private:
	std::shared_ptr<GameObject> DetachChildAt(int index, bool keepWorld);
	void UpdatePendingComponents();
	void RegisterComponent(const std::shared_ptr<Component>& component);

public:
	std::string name;
	bool selected = false;
	std::shared_ptr<Transform> transform;
	bool active = true;

	int tag = 0;
	int layer = 0;

private:
	uint64_t id;
	std::weak_ptr<GameObject> parent;
	std::vector<std::pair<uint64_t, std::shared_ptr<GameObject>>> children;
	std::unordered_map<uint64_t, std::shared_ptr<Component>> components;
	std::vector<std::shared_ptr<Component>> componentsToAdd;
	std::vector<std::shared_ptr<Component>> componentsToDestroy;

	int iterationDepth = 0;

	bool pendingDestroy = false;
	bool destroyed = false;
};

// Templates
template<class T, class... Args>
std::shared_ptr<T> GameObject::AddComponent(Args&&... args)
{
	static_assert(std::is_base_of_v<Component, T>, "T must derive from Component");

	auto comp = std::make_shared<T>(std::forward<Args>(args)...);
	comp->typeId = GetTypeId<T>();
	RegisterComponent(comp);
	return comp;
}

template<class T>
std::shared_ptr<T> GameObject::AddComponent(std::shared_ptr<T> component)
{
	static_assert(std::is_base_of_v<Component, T>, "T must derive from Component");
	if (!component) return nullptr;

	component->typeId = GetTypeId<T>();
	RegisterComponent(component);
	return component;
}

template<class T>
std::shared_ptr<T> GameObject::GetComponent() const
{
	static_assert(std::is_base_of_v<Component, T>, "T must derive from Component");

	for (const auto& c : GetAllComponents())
		if (c.second->GetType() == GetTypeId<T>())
			return std::static_pointer_cast<T>(c.second);
	return nullptr;
}

template<class T>
std::unordered_map<uint64_t, std::shared_ptr<T>> GameObject::GetComponents() const
{
	static_assert(std::is_base_of_v<Component, T>, "T must derive from Component");

	std::unordered_map<uint64_t, std::shared_ptr<T>> result;
	for (const auto& c : GetAllComponents())
		if (c.second->GetType() == GetTypeId<T>())
			result.emplace(c.first, std::static_pointer_cast<T>(c.second));
	return result;
}

template<class T>
T* GameObject::TryGetComponent() const
{
	static_assert(std::is_base_of_v<Component, T>, "T must derive from Component");

	for (const auto& c : GetAllComponents())
	{
		if (c.second->GetType() == GetTypeId<T>())
		{
			return static_cast<T*>(c.second.get());
		}
	}

	return nullptr;
}

template<class T>
std::unordered_map<uint64_t, T*> GameObject::TryGetComponents() const
{
	static_assert(std::is_base_of_v<Component, T>, "T must derive from Component");

	std::unordered_map<uint64_t, T*> results;

	for (const auto& c : GetAllComponents())
	{
		if (c.second->GetType() == GetTypeId<T>())
		{
			results.emplace(c.second->GetId(), static_cast<T*>(c.second.get()));
		}
	}

	return results;
}

template<class T>
inline std::shared_ptr<T> GameObject::FindAnyObjectByType(const bool findInactive)
{
	return SceneManager::GetActiveScene()->FindAnyObjectByType<T>(findInactive);
}

template<class T>
inline std::vector<std::shared_ptr<T>> GameObject::FindAnyObjectsByType(const bool findInactive)
{
	return SceneManager::GetActiveScene()->FindAnyObjectsByType<T>(findInactive);
}