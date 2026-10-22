#pragma once

#include "Component/Component.h"
#include "Camera/Camera.h"
#include <Utility/Json.h>

#include "Math/Matrix4x4.h"

class CameraComponent : public Component
{
public:
    Camera camera;

	void DrawInspectorFields() override;

    void SetAspectRatio(float a) { camera.SetAspectRatio(a); }

    Matrix4x4 GetProjectionMatrix() const { return camera.GetProjectionMatrix(); }
    Matrix4x4 GetViewMatrix() const; // Gets the world matrix
};

inline void from_json(json& j, const CameraComponent& camera)
{
    j = json{ {"projectionType", camera.camera.GetProjectionType()} };
}

inline void to_json(const json& j, CameraComponent& camera)
{
    camera.camera.SetProjectionType(j["projectionType"]);
}