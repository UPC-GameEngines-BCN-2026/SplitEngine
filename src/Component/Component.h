#pragma once

#include <memory>
#include <list>
#include <string>
#include "Interfaces/IGameLoop.h"


class GameObject;

class Component : public IGameLoop {
public:
	Component();
	~Component();
	virtual void Init() override = 0;
	virtual void Start() override = 0;
	virtual void PreUpdate(float dt) override = 0;
	virtual void Update(float dt) override = 0;
	virtual void PostUpdate(float dt) override = 0;
	virtual void Render(const glm::mat4& view, const glm::mat4& projection) override = 0;
	virtual void Enable() override { active = true;	}
	virtual void Disable() override { active = false; }
	virtual void Destroy() override = 0;

	void SetParent(std::shared_ptr<GameObject> parent) { this->parent = parent; }
	std::shared_ptr<GameObject> GetParent() const { return parent; }
	bool IsActive() const { return active; }
	uint64_t GetId() const { return id; }

protected:
	uint64_t id;
	std::shared_ptr<GameObject> parent;
	bool active = true;
};