#pragma once

#include <glm/glm.hpp>

class IGameLoop
{
public:
	virtual void Init() = 0;
	virtual void Start() = 0;
	virtual void PreUpdate(float dt) = 0;
	virtual void Update(float dt) = 0;
	virtual void PostUpdate(float dt) = 0;
	virtual void Render(const glm::mat4& view, const glm::mat4& projection) = 0;
	virtual void Enable() = 0;
	virtual void Disable() = 0;
	virtual void Destroy() = 0;
};