#pragma once

#include <memory>
#include "ComponentType.h"
#include "Interfaces/IGameLoop.h"

class GameObject;

class Component : public IGameLoop {
public:
	Component(ComponentType type, std::shared_ptr<GameObject> parent);
	~Component();
	virtual void Init() = 0;
	virtual void Start() = 0;
	virtual void PreUpdate() = 0;
	virtual void Update() = 0;
	virtual void PostUpdate() = 0;
	virtual void Render() = 0;
	virtual void Enable();
	virtual void Disable();
	virtual void Destroy() = 0;

	ComponentType GetType() const;
	std::shared_ptr<GameObject> GetParent() const;
	bool IsActive() const;

protected:
	ComponentType type;
	std::shared_ptr<GameObject> parent;
	bool active = true;
};