#pragma once

#include <glm/glm.hpp>
#include "Engine/Math/Matrix4x4.h"

class Module
{
public:
	virtual bool Init() { return true; }
	virtual void Start() {};

	virtual void PreUpdate(float dt) {};
	virtual void Update(float dt) {};
	virtual void PostUpdate(float dt) {};

	virtual void Render(const Matrix4x4& view, const Matrix4x4& projection) {};
	virtual void EndFrame() {}

	virtual void Enable() {};
	virtual void Disable() {};

	virtual void Destroy() {};
};