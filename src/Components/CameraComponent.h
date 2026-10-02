#pragma once

#include "Component/Component.h"
#include "Camera/Camera.h"

#include <glm/glm.hpp>

class CameraComponent : public Component
{
public:
    Camera camera;

	virtual void Init() override;
	virtual void Start() override;
	virtual void PreUpdate(float dt) override;
	virtual void Update(float dt) override;
	virtual void PostUpdate(float dt) override;
	virtual void Render(const glm::mat4& view, const glm::mat4& projection) override;
	virtual void Destroy() override;

    void SetAspectRatio(float a) { camera.SetAspectRatio(a); }

    glm::mat4 GetProjectionMatrix() const { return camera.GetProjectionMatrix(); }
    glm::mat4 GetViewMatrix() const; // Gets the world matrix
};