#pragma once

#include <memory>
#include <list>
#include "Interfaces/IGameLoop.h"
#include "Utility/ID.h"

class GameObject;

class Component : public IGameLoop {
public:
	Component() { id = ID::GetID(); }
	~Component();
	virtual void Init() override = 0;
	virtual void Start() override = 0;
	virtual void PreUpdate(float dt) override = 0;
	virtual void Update(float dt) override = 0;
	virtual void PostUpdate(float dt) override = 0;
	virtual void Render() override = 0;
	virtual void Enable() override { active = true;	}
	virtual void Disable() override { active = false; }
	virtual void Destroy() override = 0;

	std::shared_ptr<GameObject> SetParent(std::shared_ptr<GameObject> parent) { this->parent = parent; }
	std::shared_ptr<GameObject> GetParent() const { return parent; }
	bool IsActive() const { return active; }
	uint64_t GetId() const { return id; }

protected:
	uint64_t id;
	std::shared_ptr<GameObject> parent;
	bool active = true;
};