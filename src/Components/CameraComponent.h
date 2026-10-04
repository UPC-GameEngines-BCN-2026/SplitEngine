#pragma once

#include "Component/Component.h"
#include "Camera/Camera.h"

#include "Math/Matrix4x4.h"

class CameraComponent : public Component
{
public:
    Camera camera;

	virtual void Init() override;
	virtual void Start() override;
	virtual void PreUpdate(float dt) override;
	virtual void Update(float dt) override;
	virtual void PostUpdate(float dt) override;
	virtual void Render(const Matrix4x4& view, const Matrix4x4& projection) override;
	virtual void Destroy() override;

	void DrawInspectorFields() override;

    void SetAspectRatio(float a) { camera.SetAspectRatio(a); }

    Matrix4x4 GetProjectionMatrix() const { return camera.GetProjectionMatrix(); }
    Matrix4x4 GetViewMatrix() const; // Gets the world matrix
};