#pragma once

#include <glm/glm.hpp>
#include "Math/Matrix4x4.h"

class Module
{
public:
	virtual void Init() {};
	virtual void Start() {};
	virtual void PreUpdate(float dt) {};
	virtual void Update(float dt) {};
	virtual void PostUpdate(float dt) {};
	virtual void Render(const Matrix4x4& view, const Matrix4x4& projection) {};
	virtual void Enable() {};
	virtual void Disable() {};
	virtual void Destroy() {};
};