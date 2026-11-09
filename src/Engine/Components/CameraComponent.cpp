#include "CameraComponent.h"
#include "GameObject/GameObject.h"
#include "Component/ComponentRegistry.h"
#include <imgui.h>

REGISTER_COMPONENT_WITH_NAME(CameraComponent, Camera);

void CameraComponent::DrawInspectorFields()
{
    const char* projectionNames[] = { "Perspective", "Orthographic" };
    int projection = static_cast<int>(camera.GetProjectionType());
    if (ImGui::Combo("Projection Type", &projection, projectionNames, IM_ARRAYSIZE(projectionNames)))
        camera.SetProjectionType(static_cast<Camera::ProjectionType>(projection));

    if (camera.GetProjectionType() == Camera::ProjectionType::Perspective)
    {
        float fov = camera.GetFieldOfView();
        if (ImGui::DragFloat("Field of View", &fov, 0.1f, 1.0f, 179.0f, "%.2f"))
            camera.SetFieldOfView(fov);
    }
    else
    {
        float size = camera.GetOrthographicSize();
        if (ImGui::DragFloat("Orthographic Size", &size, 0.05f, 0.01f, 1000.0f, "%.2f"))
            camera.SetOrthographicSize(size);
    }

    float nearPlane = camera.GetNearPlane();
    float farPlane = camera.GetFarPlane();
    bool clipChanged = false;

    clipChanged |= ImGui::DragFloat("Near Plane", &nearPlane, 0.01f, 0.001f, farPlane - 0.01f, "%.3f");
    clipChanged |= ImGui::DragFloat("Far Plane", &farPlane, 1.0f, nearPlane + 0.01f, 100000.0f, "%.1f");

    if (clipChanged) camera.SetClipPlanes(nearPlane, farPlane);
}

Matrix4x4 CameraComponent::GetViewMatrix() const
{
    return camera.ViewFromTransform(GetGameObject()->transform->GetWorldMatrix());
}

void CameraComponent::CreateFrsutum() {
    const float halfVSide = camera.GetFarPlane() * tanf(camera.GetFieldOfView() * 0.5f);
    const float halfHSide = halfVSide * camera.GetAspectRatio();
    Vector3 front = GetViewMatrix().GetDirection().normalized();
    Vector3 right,up,aux;
    right = right.Cross(Vector3(0.0f, 1.0f, 0.0f),front);
    up = up.Cross(front, right);
    Vector3 position = GetViewMatrix().GetPosition();
    const Vector3 frontMultFar = camera.GetFarPlane() * front;

    frustum.nearFace = { position + camera.GetNearPlane() * front, front };
    frustum.farFace = { position + frontMultFar, -front };
    frustum.rightFace = { position,
                            aux.Cross(frontMultFar - right * halfHSide, up) };
    frustum.leftFace = { position,
                            aux.Cross(up,frontMultFar + right * halfHSide) };
    frustum.topFace = { position,
                            aux.Cross(right, frontMultFar - up * halfVSide) };
    frustum.bottomFace = { position,
                            aux.Cross(frontMultFar + up * halfVSide, right) };
}