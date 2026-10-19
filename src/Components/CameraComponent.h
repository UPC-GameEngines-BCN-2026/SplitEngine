#pragma once

#include "Component/Component.h"
#include "Camera/Camera.h"

#include "Math/Matrix4x4.h"

class CameraComponent : public Component
{
public:
    Camera camera;

	void DrawInspectorFields() override;

    void SetAspectRatio(float a) { camera.SetAspectRatio(a); }

    Matrix4x4 GetProjectionMatrix() const { return camera.GetProjectionMatrix(); }
    Matrix4x4 GetViewMatrix() const; // Gets the world matrix
    float n;
};