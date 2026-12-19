#pragma once

#include <cstdint>
#include <list>
#include <memory>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <optional>
#include <vector>

#include "Component/Component.h"
#include "Components/Transform.h"
#include <Math/Bounds.h>
#include <nlohmann/json.hpp>

namespace Engine
{
	using json = nlohmann::json;

	class Scene;

	enum BodyType { //temporally inside of gameobject class since there's no physics yet
		STATIC,
		DYNAMIC,
		KINEMATIC
	};

	class GameObject : public Module, public std::enable_shared_from_this<GameObject>
	{
	public:
		// Constructor
		GameObject(uint64_t id, std::string name, Transform transform, std::shared_ptr<GameObject> parent = nullptr);

		GameObject(std::shared_ptr<GameObject> parent = nullptr);
		GameObject(std::string name, std::shared_ptr<GameObject> parent = nullptr);
		GameObject(Transform transform, std::shared_ptr<GameObject> parent = nullptr);
		GameObject(std::string name, Transform transform, std::shared_ptr<GameObject> parent = nullptr);

		//GameObject(const GameObject&) = delete;
		GameObject& operator=(const GameObject&) = delete;

		virtual ~GameObject();

		// Static functions
		static std::shared_ptr<GameObject> Initialize(const std::string& name = "New object", std::shared_ptr<GameObject> parent = nullptr);
		static std::shared_ptr<GameObject> InitializeFromJson(const std::string& name = "New object", std::shared_ptr<GameObject> parent = nullptr, uint64_t id = -1);
		static std::shared_ptr<GameObject> Duplicate(std::shared_ptr<GameObject> copiedGameObject);
		static void Delete(std::shared_ptr<GameObject> gameObject);

		static std::shared_ptr<GameObject> Find(const std::string& name);
		static std::shared_ptr<GameObject> FindById(uint64_t id);

		template<class T>
		static std::shared_ptr<T> FindAnyObjectByType(const bool findInactive = false);

		template<class T>
		static std::vector<std::shared_ptr<T>> FindAnyObjectsByType(const bool findInactive = false);

		static void CreateObjectsJSON(const json& oj);
		json SaveObjectsJSON();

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

		void RenderComponents(const Matrix4x4& view, const Matrix4x4& projection, const std::shared_ptr<Frustum> frustum = nullptr);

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

		void DeleteAllChildren() const;
		std::shared_ptr<GameObject> RemoveChild(const uint64_t id);
		std::shared_ptr<GameObject> RemoveChildInPosition(const uint64_t  i);
		std::vector<std::pair<uint64_t, std::shared_ptr<GameObject>>> RemoveChildren(const std::unordered_set<uint64_t>& ids);

		std::shared_ptr<GameObject> FindChildByName(const std::string& name) const;
		std::shared_ptr<GameObject> FindChildById(uint64_t id) const;
		bool HasChild(uint64_t childId) const;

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

		void DeleteComponents(const std::unordered_set<uint64_t>& ids);
		void DeleteComponent(const uint64_t id);

		// State and identity
		bool IsActive() const;
		bool IsPendingDestroy() const;
		bool IsDestroyed() const;
		uint64_t GetId() const;
		std::string GetName() const;

		void SetName(std::string name);

		std::string GetTagName() const;
		std::string GetLayerName() const;
		uint64_t SetTagByName(const std::string name);
		uint64_t SetLayerByName(const std::string name);

		bool CompareTag(const std::shared_ptr<GameObject> other) const;
		bool CanCollide(const std::shared_ptr<GameObject> other) const;

		bool GetSelected() const;
		void SetSelected(bool b);

		BodyType GetBodyType() const;
		void SetStatic(bool value);

		bool GetVisible() const { return visible; }
		void SetVisible(bool _visible) { visible = _visible; }

		void RefreshBounds();
		Bounds GetRendererBounds(bool includeChildren = false, bool onlyActiveChildren = false) const;
		Bounds GetWorldBounds(bool includeChildren = true) const;

	private:
		friend class Scene;

		void MarkPendingDestroy();
		void RemoveFromParent();
		std::shared_ptr<GameObject> DetachChildAt(int index, bool keepWorld);
		void UpdatePendingComponents();
		void RegisterComponent(const std::shared_ptr<Component>& component);
		void ApplyPending();

		void CollectBounds(Bounds& out, bool includeChildren, bool onlyActive) const;

		template<class T>
		void ForEachActiveChild(T&& t);

	public:
		std::string name;
		bool selected = false;
		std::shared_ptr<Transform> transform;
		bool active = true;

		int tag = 0;
		int layer = 0;

	private:
		uint64_t id;
		Scene* scene = nullptr;
		std::weak_ptr<GameObject> parent;
		std::vector<std::pair<uint64_t, std::shared_ptr<GameObject>>> children;
		std::unordered_map<uint64_t, std::shared_ptr<Component>> components;
		std::vector<std::shared_ptr<Component>> componentsToAdd;
		std::vector<std::shared_ptr<Component>> componentsToDestroy;

		bool initialized = false;
		bool started = false;

		int iterationDepth = 0;

		bool pendingDestroy = false;
		bool destroyed = false;
		BodyType bodyType = BodyType::STATIC;

		bool visible = false;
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
	void GameObject::ForEachActiveChild(T&& t)
	{
		for (size_t i = 0; i < children.size(); ++i)
		{
			auto child = children[i].second;
			if (child->IsActive()) t(child);
		}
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
}