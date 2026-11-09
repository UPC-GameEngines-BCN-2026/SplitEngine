#pragma once

#include "Component/Component.h"
#include "Camera/Camera.h"
#include <Utility/Json.h>

#include "Math/Matrix4x4.h"

struct Plane {
    Vector3 pos{ 0.0f,0.0f,0.0f };
    Vector3 normal = { 0.0f,1.0f,0.0f };
    //float distance = 0.0f; //from origin 

};

struct Frustum {
    Plane topFace;
    Plane bottomFace;
    Plane rightFace;
    Plane leftFace;
    Plane farFace;
    Plane nearFace;
};

class CameraComponent : public Component
{
public:
    Camera camera;

	void DrawInspectorFields() override;

    void SetAspectRatio(float a) { camera.SetAspectRatio(a); }

    Matrix4x4 GetProjectionMatrix() const { return camera.GetProjectionMatrix(); }
    Matrix4x4 GetViewMatrix() const; // Gets the world matrix
    Frustum GetFrustum() const { return frustum; }

    void CreateFrsutum();

private:
    Frustum frustum;
};

inline void to_json(json& j, const CameraComponent& camera)
{
    j = json
    {
        {"projectionType", camera.camera.GetProjectionType()},
        {"fieldOfView", camera.camera.GetFieldOfView()},
        {"nearPlane", camera.camera.GetNearPlane()},
        {"farPlane", camera.camera.GetFarPlane()},
        {"orthographicSize", camera.camera.GetOrthographicSize()},
        {"aspectRatio", camera.camera.GetAspectRatio()},
    };
}

inline void from_json(const json& j, CameraComponent& camera)
{
    camera.camera.SetProjectionType(j["projectionType"]);
    camera.camera.SetFieldOfView(j["fieldOfView"]);
    camera.camera.SetClipPlanes(j["nearPlane"], j["farPlane"]);
    camera.camera.SetOrthographicSize(j["orthographicSize"]);
    camera.camera.SetAspectRatio(j["aspectRatio"]);
}