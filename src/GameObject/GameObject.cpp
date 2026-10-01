#include "GameObject.h"

GameObject::GameObject(std::shared_ptr<GameObject> parent) : name("New object"), transform(Transform()), parent(parent) { id = ID::GetID(); }

GameObject::GameObject(std::string name, std::shared_ptr<GameObject> parent) : name(name), transform(Transform()), parent(parent) { id = ID::GetID(); }

GameObject::GameObject(Transform transform, std::shared_ptr<GameObject> parent) : name("New object"), transform(transform), parent(parent) { id = ID::GetID(); }

GameObject::GameObject(std::string name, Transform transform, std::shared_ptr<GameObject> parent) : name(name), transform(transform), parent(parent) { id = ID::GetID(); }

GameObject::~GameObject()
{
	Destroy();
}

void GameObject::Init() 
{
	for (auto& c : components) c.second->Init();
	for (auto& o : children) o.second->Init();
}

void GameObject::Start() 
{
	for (auto& c : components) c.second->Start();
	for (auto& o : children) o.second->Start();
}

void GameObject::PreUpdate(float dt) 
{
	for (auto& c : components) c.second->PreUpdate(dt);
	for (auto& o : children) o.second->PreUpdate(dt);
}

void GameObject::Update(float dt) 
{
	for (auto& c : components) c.second->Update(dt);
	for (auto& o : children) o.second->Update(dt);
}

void GameObject::PostUpdate(float dt) 
{
	for (auto& c : components) c.second->PostUpdate(dt);
	for (auto& o : children) o.second->PostUpdate(dt);
}

void GameObject::Render() 
{
	for (auto& c : components) c.second->Render();
	for (auto& o : children) o.second->Render();
}

void GameObject::Enable() 
{
	for (auto& c : components) c.second->Enable();
	for (auto& o : children) o.second->Enable();
	active = true;
}

void GameObject::Disable() 
{
	for (auto& c : components) c.second->Disable();
	for (auto& o : children) o.second->Disable();
	active = false;
}

void GameObject::Destroy() 
{
	for (auto& c : components) c.second->Destroy();
	for (auto& o : children) o.second->Destroy();
	components.clear();
	children.clear();
}

void GameObject::SetTransform(Transform transform) 
{
	this->transform = transform;
}

Transform& GameObject::GetTransform() 
{
	return transform;
}

void GameObject::SetParent(std::shared_ptr<GameObject> parent) 
{
	// if object passed is children or subchildren of this -> return
	this->parent = parent;
}

std::shared_ptr<GameObject> GameObject::GetParent() const 
{
	return parent;
}

std::unordered_map<uint64_t, std::shared_ptr<GameObject>> GameObject::GetChildren() const 
{
	return children;
}

std::unordered_map<uint64_t, std::shared_ptr<GameObject>> GameObject::GetChildren(std::unordered_set<uint64_t> ids)
{
	std::unordered_map<uint64_t, std::shared_ptr<GameObject>> gameObjects;
	for (auto& id : ids) gameObjects.emplace(id, children[id]);
	return gameObjects;
}

std::shared_ptr<GameObject> GameObject::GetChild(uint64_t id)
{
	return children[id];
}

std::shared_ptr<GameObject> GameObject::AddChild(std::shared_ptr<GameObject> gameObject) 
{
	children.emplace(gameObject->GetId(), gameObject);
}

std::shared_ptr<GameObject> GameObject::AddChildren(std::list<std::shared_ptr<GameObject>> gameObjects) 
{
	for (auto& o : gameObjects) children.emplace(o->GetId(), o);
}

void GameObject::DeleteChild(uint64_t id)
{
	children[id]->Destroy();
	children.erase(id);
}

std::shared_ptr<GameObject> GameObject::RemoveChild(uint64_t id)
{
	auto& child = children[id];
	return child;
}

void GameObject::DeleteChildren(std::unordered_set<uint64_t> ids)
{
	for (auto& id : ids) children.erase(id);
}

std::unordered_map<uint64_t, std::shared_ptr<GameObject>> GameObject::RemoveChildren(std::unordered_set<uint64_t> ids)
{
	std::unordered_map<uint64_t, std::shared_ptr<GameObject>> gameObjects;
	for (auto& id : ids)
	{
		gameObjects.emplace(id, children[id]);
		children.erase(id);
	}
	return gameObjects;
}

std::unordered_map<uint64_t, std::shared_ptr<Component>> GameObject::GetComponents() const 
{
	return components;
}

std::unordered_map<uint64_t, std::shared_ptr<Component>> GameObject::GetComponents(std::unordered_set<uint64_t> ids)
{
	std::unordered_map<uint64_t, std::shared_ptr<Component>> filtered;
	for (auto& id : ids) filtered.emplace(id, components[id]);
	return filtered;
}

std::shared_ptr<Component> GameObject::GetComponent(uint64_t id) 
{
	return components[id];
}

void GameObject::DeleteComponents(std::unordered_set<uint64_t> ids)
{
	for (auto& id : ids) components.erase(id);
}

void GameObject::DeleteComponent(uint64_t id) 
{
	components.erase(id);
}

bool GameObject::IsActive() const 
{
	return active;
}

uint64_t GameObject::GetId() const 
{
	return id;
}

std::string GameObject::GetName() const 
{
	return name;
}

void GameObject::SetName(std::string name)
{
	this->name = name;
}