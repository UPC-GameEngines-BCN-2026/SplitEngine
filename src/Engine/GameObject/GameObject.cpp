#include "GameObject.h"

#include <algorithm>

#include "Utility/ID.h"
#include "Scene/SceneManager.h"
#include "Utility/SelectionManager.h"
#include <Utility/TagManager.h>
#include <Utility/LayerManager.h>
#include <Component/ComponentRegistry.h>
#include <Utility/Json.h>

#include <Components/MeshRenderer.h>
#include <Components/CameraComponent.h>
#include <Components/SpriteRenderer.h>

namespace Engine
{
	namespace
	{
		struct IterationScope
		{
			int& depth;
			explicit IterationScope(int& d) : depth(d) { ++depth; }
			~IterationScope() { --depth; }
		};
	}

#pragma region Constructor

	GameObject::GameObject(std::shared_ptr<GameObject> parent) : GameObject("New object", Transform(), parent) {}
	GameObject::GameObject(std::string name, std::shared_ptr<GameObject> parent) : GameObject(name, Transform(), parent) {}
	GameObject::GameObject(Transform transform, std::shared_ptr<GameObject> parent) : GameObject("New object", transform, parent) {}
	GameObject::GameObject(std::string name, Transform transform, std::shared_ptr<GameObject> parent) : GameObject(ID::GetID(), std::move(name), transform, parent) {}
	GameObject::GameObject(uint64_t id, std::string name, Transform transform, std::shared_ptr<GameObject> parent) : id(id), name(std::move(name)), transform(new Transform(transform)), parent(parent)
	{
		if (parent) this->transform->parent = parent->transform.get();
	}

	GameObject::~GameObject() {}

#pragma endregion

#pragma region Static functions

	std::shared_ptr<GameObject> GameObject::Initialize(const std::string& name, std::shared_ptr<GameObject> parent)
	{
		auto go = std::make_shared<GameObject>(name, parent);

		if (parent) parent->AddChild(go, false);
		if (auto activeScene = SceneManager::GetActiveScene()) activeScene->AddGameObject(go);
		go->transform->SetGameObject(go);

		return go;
	}

	std::shared_ptr<GameObject> GameObject::InitializeFromJson(const std::string& name, std::shared_ptr<GameObject> parent, uint64_t id)
	{
		auto go = std::make_shared<GameObject>(id, name, Transform(), parent);

		if (parent) parent->AddChild(go, false);
		if (auto activeScene = SceneManager::GetActiveScene()) activeScene->AddGameObject(go);
		go->transform->SetGameObject(go);

		return go;
	}
	std::shared_ptr<GameObject> GameObject::Duplicate(std::shared_ptr<GameObject> copiedGameObject)
	{
		auto go = std::make_shared<GameObject>(copiedGameObject->GetName(),copiedGameObject->GetParent());
		for (auto c : copiedGameObject->GetAllComponents()){
			auto component = std::make_shared<Component>(*c.second);
			go->AddComponent(component);
		}
		if (go->GetParent()!=nullptr) go->GetParent()->AddChild(go, false);
		if (auto activeScene = SceneManager::GetActiveScene()) activeScene->AddGameObject(go);
		go->transform->SetGameObject(go);

		return go;
	}

	void GameObject::Delete(std::shared_ptr<GameObject> go)
	{
		if (!go || go->pendingDestroy || go->destroyed) return;

		if (!go->scene)
		{
			go->RemoveFromParent();
			go->Destroy();
			return;
		}

		go->MarkPendingDestroy();
		go->scene->QueueDestroy(go);
	}

	void GameObject::MarkPendingDestroy()
	{
		pendingDestroy = true;
		for (auto& [id, child] : children) child->MarkPendingDestroy();
	}

	std::shared_ptr<GameObject> GameObject::Find(const std::string& name)
	{
		auto scene = SceneManager::GetActiveScene();
		return scene ? scene->Find(name) : nullptr;
	}

	std::shared_ptr<GameObject> GameObject::FindById(uint64_t id)
	{
		auto scene = SceneManager::GetActiveScene();
		return scene ? scene->FindGameObjectById(id) : nullptr;
	}

	void GameObject::CreateObjectsJSON(const json& oj)
	{
		auto gameObject = InitializeFromJson(oj["name"], (oj["parent"] != -1) ? FindById(oj["parent"]) : nullptr, oj["id"]);
		gameObject->active = oj["active"];
		gameObject->layer = oj["layer"];
		gameObject->tag = oj["tag"];
		gameObject->SetStatic(oj.value("static", true));

		if (oj.contains("transform")) oj["transform"].get_to(*gameObject->transform);

		auto& registry = ComponentRegistry::Get();
		if (oj.contains("components"))
		{
			for (const auto& c : oj["components"])
			{
				const auto& serializer = registry.GetSerializerByName(c.value("type", ""));
				if (!serializer) { LOG_ERROR("Unknown component in scene file"); continue; }
				serializer->load(*gameObject, c);
			}
		}
	}

	json GameObject::SaveObjectsJSON()
	{
		json j;
		j["id"] = id;
		j["name"] = name;
		j["parent"] = parent.lock() ? parent.lock()->GetId() : -1;
		j["active"] = active;
		j["tag"] = tag;
		j["layer"] = layer;
		j["static"] = bodyType == BodyType::STATIC;

		j["transform"] = *transform;

		auto& registry = ComponentRegistry::Get();
		for (auto& c : components)
		{
			// To get the component
			const auto& serializer = registry.GetSerializerByTypeId(c.second->typeId);
			j["components"].push_back({
				{ "type",	registry.GetName(c.second.get()) }, // Type of component
				{ "active", c.second->active },					// Active
				{ "id",		c.second->id },						// ID
				{ "data",	serializer->save(*c.second) }		// Save the component values (data)
				});
		}

		return j;
	}

#pragma endregion

#pragma region Game loop

	bool GameObject::Init()
	{
		if (initialized) return true;
		initialized = true;

		IterationScope scope(iterationDepth);
		for (auto& c : components) if (c.second->IsActive()) c.second->Init();
		ForEachActiveChild([](auto& child) { child->Init(); });
		return true;
	}

	void GameObject::Start()
	{
		if (started) return;
		started = true;

		IterationScope scope(iterationDepth);
		for (auto& c : components) if (c.second->IsActive()) c.second->Start();
		ForEachActiveChild([](auto& child) { child->Start(); });
	}

	void GameObject::PreUpdate(float dt)
	{
		IterationScope scope(iterationDepth);
		for (auto& c : components) if (c.second->IsActive()) c.second->PreUpdate(dt);
		ForEachActiveChild([&](auto& child) { child->PreUpdate(dt); });
	}

	void GameObject::Update(float dt)
	{
		IterationScope scope(iterationDepth);
		for (auto& c : components) if (c.second->IsActive()) c.second->Update(dt);
		ForEachActiveChild([&](auto& child) { child->Update(dt); });
	}

	void GameObject::PostUpdate(float dt)
	{
		IterationScope scope(iterationDepth);
		for (auto& c : components) if (c.second->IsActive()) c.second->PostUpdate(dt);
		ForEachActiveChild([&](auto& child) { child->PostUpdate(dt); });

		if (!componentsToDestroy.empty() || !componentsToAdd.empty())
			UpdatePendingComponents();
	}

	void GameObject::Render(const Matrix4x4& view, const Matrix4x4& projection, const std::shared_ptr<Frustum> frustum)
	{
		RenderComponents(view, projection, frustum);

		IterationScope scope(iterationDepth);
		ForEachActiveChild([&](auto& child) { child->Render(view, projection, frustum); });
	}

	void GameObject::Enable()
	{
		for (auto& c : components) c.second->Enable();
		for (auto& o : children)   o.second->Enable();
		active = true;

		if (scene) scene->MarkOctreeDirty(shared_from_this());
	}

	void GameObject::Disable()
	{
		for (auto& c : components) c.second->Disable();
		for (auto& o : children)   o.second->Disable();
		active = false;

		if (scene) scene->MarkOctreeDirty(shared_from_this());
	}

	void GameObject::Destroy()
	{
		if (destroyed) return;
		destroyed = true;
		pendingDestroy = true;

		for (auto& c : components) c.second->Destroy();
		for (auto& o : children)   o.second->Destroy();

		componentsToDestroy.clear();
		componentsToAdd.clear();
		components.clear();
		children.clear();
		parent.reset();
		scene = nullptr;
		transform->parent = nullptr;
	}

	void GameObject::RenderComponents(const Matrix4x4& view, const Matrix4x4& projection, const std::shared_ptr<Frustum> frustum)
	{
		IterationScope scope(iterationDepth);
		for (auto& c : components) if (c.second->IsActive()) c.second->Render(view, projection, frustum);
	}

#pragma endregion

#pragma region Hierarchy

	void GameObject::SetParent(std::shared_ptr<GameObject> newParent, bool worldPositionStays)
	{
		if (!newParent) return;
		SetParentInPosition(newParent, (int)newParent->children.size(), worldPositionStays);
	}

	void GameObject::SetParentInPosition(std::shared_ptr<GameObject> newParent, int i, bool worldPositionStays)
	{
		if (!newParent) return;
		auto self = shared_from_this();

		if (newParent == self) return;
		if (newParent->IsDescendantOf(self)) return;

		const Matrix4x4 world = transform->GetWorldMatrix();

		if (auto oldParent = parent.lock())
		{
			int oldIndex = oldParent->GetChildPosition(id);
			if (oldIndex >= 0)
			{
				oldParent->DetachChildAt(oldIndex, worldPositionStays);
				if (oldParent == newParent && oldIndex < i) --i;
			}
		}

		i = std::clamp(i, 0, (int)newParent->children.size());

		parent = newParent;
		transform->parent = newParent->transform.get();
		newParent->children.insert(newParent->children.begin() + i, std::make_pair(id, self));

		if (worldPositionStays) transform->SetWorldMatrix(world);
	}

	std::shared_ptr<GameObject> GameObject::GetParent() const
	{
		return parent.lock();
	}

	bool GameObject::IsDescendantOf(const std::shared_ptr<GameObject>& other) const
	{
		for (auto p = parent.lock(); p; p = p->parent.lock())
			if (p == other) return true;
		return false;
	}

	const std::vector<std::pair<uint64_t, std::shared_ptr<GameObject>>>& GameObject::GetChildren() const
	{
		return children;
	}

	const std::unordered_map<uint64_t, std::shared_ptr<GameObject>> GameObject::GetChildrenMap() const
	{
		std::unordered_map<uint64_t, std::shared_ptr<GameObject>> map;
		for (auto& [id, child] : children) map.emplace(id, child);
		return map;
	}

	std::vector<std::pair<uint64_t, std::shared_ptr<GameObject>>> GameObject::GetChildren(const std::unordered_set<uint64_t>& ids) const
	{
		std::vector<std::pair<uint64_t, std::shared_ptr<GameObject>>> result;
		for (auto id : ids)
		{
			for (int i = 0; i < children.size(); i++) {
				if (children[i].first == id) {
					result.emplace_back(id, children[i].second);
					break;
				}
			}
		}
		return result;
	}

	std::shared_ptr<GameObject> GameObject::GetChild(const uint64_t id) const
	{
		for (int i = 0; i < children.size(); i++) {
			if (children[i].first == id) {
				return children[i].second;
			}
		}
		return nullptr;
	}

	int GameObject::GetChildPosition(const uint64_t id) const
	{
		for (int i = 0; i < children.size(); i++) {
			if (children[i].first == id) {
				return i;
			}
		}
		return -1;
	}

	void GameObject::AddChild(const std::shared_ptr<GameObject> go, bool worldPositionStays)
	{
		if (!go) return;
		go->SetParent(shared_from_this(), worldPositionStays);
	}

	void GameObject::AddChildInPosition(const std::shared_ptr<GameObject> go, const int i, bool worldPositionStays)
	{
		if (!go) return;
		go->SetParentInPosition(shared_from_this(), i, worldPositionStays);
	}

	void GameObject::AddChildren(const std::list<std::shared_ptr<GameObject>>& gameObjects)
	{
		for (auto& o : gameObjects) AddChild(o);
	}

	void GameObject::DeleteAllChildren() const
	{
		auto copy = children;
		for (auto& [id, child] : copy) Delete(child);
	}

	std::shared_ptr<GameObject> GameObject::RemoveChild(const uint64_t id)
	{
		return DetachChildAt(GetChildPosition(id), true);
	}

	std::shared_ptr<GameObject> GameObject::RemoveChildInPosition(const uint64_t i)
	{
		return DetachChildAt(static_cast<int>(i), true);
	}

	std::vector<std::pair<uint64_t, std::shared_ptr<GameObject>>> GameObject::RemoveChildren(const std::unordered_set<uint64_t>& ids)
	{
		std::vector<std::pair<uint64_t, std::shared_ptr<GameObject>>> removed;
		for (auto id : ids)
			if (auto child = RemoveChild(id)) removed.emplace_back(id, child);
		return removed;
	}

	std::shared_ptr<GameObject> GameObject::FindChildByName(const std::string& childName) const
	{
		for (const auto& o : children)
		{
			if (o.second->GetName() == childName) return o.second;
			if (auto found = o.second->FindChildByName(childName)) return found;
		}
		return nullptr;
	}

	std::shared_ptr<GameObject> GameObject::FindChildById(const uint64_t childId) const
	{
		for (const auto& o : children) {
			if (o.second->GetId() == childId) return o.second;
			if (auto found = o.second->FindChildById(childId)) return found;
		}
		return nullptr;
	}

	bool GameObject::HasChild(const uint64_t childId) const
	{
		return FindChildById(childId) != nullptr;
	}

	void GameObject::RemoveFromParent()
	{
		if (auto p = parent.lock())
		{
			int i = p->GetChildPosition(id);
			if (i >= 0) p->children.erase(p->children.begin() + i);
		}
		parent.reset();
	}

	std::shared_ptr<GameObject> GameObject::DetachChildAt(int index, bool keepWorld)
	{
		if (index < 0 || index >= (int)children.size()) return nullptr;

		auto child = children[index].second;
		const Matrix4x4 world = child->transform->GetWorldMatrix();

		children.erase(children.begin() + index);
		child->parent.reset();
		child->transform->parent = nullptr;

		if (keepWorld) child->transform->SetWorldMatrix(world);
		return child;
	}

#pragma endregion

#pragma region Components

	const std::unordered_map<uint64_t, std::shared_ptr<Component>>& GameObject::GetComponents() const
	{
		return components;
	}

	const std::unordered_map<uint64_t, std::shared_ptr<Component>> GameObject::GetAllComponents() const
	{
		std::unordered_map<uint64_t, std::shared_ptr<Component>> components = this->components;
		components.emplace(transform->GetId(), transform);
		return components;
	}

	std::unordered_map<uint64_t, std::shared_ptr<Component>> GameObject::GetComponents(const std::unordered_set<uint64_t>& ids) const
	{
		std::unordered_map<uint64_t, std::shared_ptr<Component>> result;
		if (ids.count(transform->GetId())) result.emplace(transform->GetId(), transform);
		for (auto id : ids)
		{
			auto it = components.find(id);
			if (it != components.end()) result.emplace(id, it->second);
		}
		return result;
	}

	std::shared_ptr<Component> GameObject::GetComponent(const uint64_t id) const
	{
		if (transform->GetId() == id) return transform;
		auto it = components.find(id);
		return it != components.end() ? it->second : nullptr;
	}

	void GameObject::DeleteComponents(const std::unordered_set<uint64_t>& ids)
	{
		for (auto id : ids) DeleteComponent(id);
	}

	void GameObject::DeleteComponent(const uint64_t id)
	{
		auto it = components.find(id);
		if (it == components.end()) return;

		if (std::find(componentsToDestroy.begin(), componentsToDestroy.end(), it->second) != componentsToDestroy.end()) return;
		componentsToDestroy.push_back(it->second);
	}

	void GameObject::UpdatePendingComponents()
	{
		for (auto& c : componentsToDestroy)
		{
			components.erase(c->GetId());
			c->Destroy();
		}
		componentsToDestroy.clear();

		for (auto& c : componentsToAdd) components.emplace(c->GetId(), c);
		for (auto& c : componentsToAdd) if (c->IsActive()) { c->Init(); c->Start(); }
		componentsToAdd.clear();
		if (scene) scene->MarkOctreeDirty(shared_from_this());
	}

	void GameObject::RegisterComponent(const std::shared_ptr<Component>& component)
	{
		component->gameObject = shared_from_this();

		if (iterationDepth > 0) componentsToAdd.push_back(component);
		else
		{
			components.emplace(component->GetId(), component);
			if (initialized && component->IsActive()) component->Init();
		}

		if (scene) scene->MarkOctreeDirty(shared_from_this());
	}

	void GameObject::ApplyPending()
	{
		if (!componentsToDestroy.empty() || !componentsToAdd.empty())
			UpdatePendingComponents();

		for (size_t i = 0; i < children.size(); ++i)
			children[i].second->ApplyPending();
	}

	void GameObject::CollectBounds(Bounds& out, bool includeChildren, bool onlyActive) const
	{
		if (auto* mr = TryGetComponent<MeshRenderer>())   out.Encapsulate(mr->GetWorldBounds());
		if (auto* sr = TryGetComponent<SpriteRenderer>()) out.Encapsulate(sr->GetWorldBounds());

		if (!includeChildren) return;
		for (const auto& [id, child] : GetChildren())
			if (child && (!onlyActive || child->IsActive())) child->CollectBounds(out, true, onlyActive);
	}

#pragma endregion

#pragma region State and identity

	bool GameObject::IsActive() const { return active; }
	bool GameObject::IsPendingDestroy() const { return pendingDestroy; }
	bool GameObject::IsDestroyed() const { return destroyed; }
	uint64_t GameObject::GetId() const { return id; }
	std::string GameObject::GetName() const { return name; }
	bool GameObject::GetSelected() const { return selected; }
	BodyType GameObject::GetBodyType() const { return bodyType; }

	void GameObject::SetStatic(bool value)
	{
		const BodyType type = value ? BodyType::STATIC : BodyType::DYNAMIC;
		if (bodyType == type) return;
		bodyType = type;
		if (scene) scene->MarkOctreeDirty(shared_from_this());
	}

	void GameObject::RefreshBounds()
	{
		if (auto* mr = TryGetComponent<MeshRenderer>())   mr->UpdateAABB();
		else if (auto* sr = TryGetComponent<SpriteRenderer>()) sr->UpdateAABB();

		for (auto& [id, child] : children) child->RefreshBounds();

		if (scene) scene->MarkOctreeDirty(shared_from_this());
	}

	Bounds GameObject::GetRendererBounds(bool includeChildren, bool onlyActiveChildren) const
	{
		Bounds b;
		CollectBounds(b, includeChildren, onlyActiveChildren);
		return b;
	}

	Bounds GameObject::GetWorldBounds(bool includeChildren) const
	{
		Bounds b = GetRendererBounds(includeChildren, true);
		if (!b.valid) b.Encapsulate(transform->GetWorldPosition());
		return b;
	}

	void GameObject::SetName(std::string newName) { name = std::move(newName); }

	std::string GameObject::GetTagName() const
	{
		return *TagManager::Get().GetTag(tag);
	}

	std::string GameObject::GetLayerName() const
	{
		return *LayerManager::Get().GetLayer(layer);
	}

	uint64_t GameObject::SetTagByName(const std::string name)
	{
		uint64_t id = TagManager::Get().GetTagId(name);
		if (id != (uint64_t)-1) tag = id;
		return tag;
	}

	uint64_t GameObject::SetLayerByName(const std::string name)
	{
		uint64_t id = LayerManager::Get().GetLayerId(name);
		if (id != (uint64_t)-1) layer = id;
		return layer;
	}

	bool GameObject::CompareTag(const std::shared_ptr<GameObject> other) const
	{
		return tag == other->tag;
	}

	bool GameObject::CanCollide(const std::shared_ptr<GameObject> other) const
	{
		return LayerManager::Get().GetCollisionMatrix().CanCollide(layer, other->layer);
	}

	void GameObject::SetSelected(bool b)
	{
		selected = b;
	}

#pragma endregion
}