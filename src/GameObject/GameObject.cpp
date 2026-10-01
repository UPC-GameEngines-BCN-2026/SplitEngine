#include "GameObject.h"

GameObject::GameObject() : name("New object"), transform(Transform()) { id = ID::GetID(); }

GameObject::GameObject(std::string name) : name(name), transform(Transform()) { id = ID::GetID(); }

GameObject::GameObject(Transform transform) : name("New object"), transform(transform) { id = ID::GetID(); }

GameObject::GameObject(std::string name, Transform transform) : name(name), transform(transform) { id = ID::GetID(); }

GameObject::~GameObject()
{
	Destroy();
}

void GameObject::Init() {
	
}

void GameObject::Start() {
	
}

void GameObject::PreUpdate(float dt) {
	
}

void GameObject::Update(float dt) {
	
}

void GameObject::PostUpdate(float dt) {
	
}

void GameObject::Render() {
	
}

void GameObject::Enable() {
	
}

void GameObject::Disable() {
	
}

void GameObject::Destroy() {
	
}

Transform& GameObject::GetTransform() {
	
}

void GameObject::SetTransform(Transform transform) {
	
}

std::shared_ptr<GameObject> GameObject::GetParent() {
	
}

std::unordered_map<uint64_t, std::shared_ptr<GameObject>> GameObject::GetChildren() {
	
}

std::unordered_map<uint64_t, std::shared_ptr<Component>> GameObject::GetComponents() {
	
}

std::unordered_map<uint64_t, std::shared_ptr<Component>> GameObject::GetComponents() {
	
}

std::unordered_map<uint64_t, std::shared_ptr<Component>> GameObject::GetComponents(ComponentType type) {
	
}

std::shared_ptr<T> GameObject::GetComponent() {
	
}

std::shared_ptr<Component> GameObject::GetComponent(ComponentType type) {
	
}

std::shared_ptr<Component> GameObject::GetComponent(uint64_t id) {
	
}

std::shared_ptr<T> GameObject::AddComponent(Args&&... args) {
	
}

void GameObject::DeleteComponents() {
	
}

void GameObject::DeleteComponents(ComponentType type) {
	
}

void GameObject::DeleteComponent(uint64_t id) {
	
}

bool GameObject::IsActive() {
	
}

uint64_t GameObject::GetId() {
	
}

std::string GameObject::GetName() {
	
}