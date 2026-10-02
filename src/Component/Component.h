#pragma once

#include <memory>
#include <string>
#include <cstdint>
#include "Interfaces/IGameLoop.h"

class GameObject;

// Identifier
using TypeId = const void*;

template<class T>
inline TypeId GetTypeId()
{
	static const char marker = 0;
	return &marker;
}

// Base class of all the components (and scripts)
class Component : public IGameLoop
{
public:
	Component();
	virtual ~Component();

	// Game loop
	virtual void Init() override = 0;
	virtual void Start() override = 0;
	virtual void PreUpdate(float dt) override = 0;
	virtual void Update(float dt) override = 0;
	virtual void PostUpdate(float dt) override = 0;
	virtual void Render(const glm::mat4& view, const glm::mat4& projection) override = 0;
	virtual void Destroy() override = 0;
	virtual std::string GetComponentTypeName() { return "Component"; } // make abstract later to force override
	virtual void DrawInspectorFields() {} // make abstract later to force override

	virtual void Enable() override { active = true; }
	virtual void Disable() override { active = false; }

	// It is a weak pointer to avoid circular references, but we can get a shared pointer with GetGameObject()
	void SetGameObject(std::shared_ptr<GameObject> object) { gameObject = object; }
	std::shared_ptr<GameObject> GetGameObject() const { return gameObject.lock(); }

	// State and identity
	bool IsActive() const  { return active; }
	uint64_t GetId() const { return id; }
	TypeId GetType() const { return typeId; }

	bool active = true;

protected:
	uint64_t id = 0;
	std::weak_ptr<GameObject> gameObject;

private:
	friend class GameObject;	// GameObject sets the typeId when adding a component
	TypeId typeId = nullptr;
};