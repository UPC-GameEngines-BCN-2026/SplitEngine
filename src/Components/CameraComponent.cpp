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
    return Camera::ViewFromTransform(GetGameObject()->transform->GetWorldMatrix());
}

void CameraComponent::Init()
{
}

void CameraComponent::Start()
{
}

void CameraComponent::PreUpdate(float dt)
{
}

void CameraComponent::Update(float dt)
{
}

void CameraComponent::PostUpdate(float dt)
{
}

void CameraComponent::Render(const Matrix4x4& view, const Matrix4x4& projection)
{
}

void CameraComponent::Destroy()
{
}