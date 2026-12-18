#include "CameraComponent.h"
#include <Scene/SceneManager.h>
#include "GameObject/GameObject.h"
#include "Component/ComponentRegistry.h"
#include <Utility/Gizmos.h>
#include <imgui.h>

namespace Engine
{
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

        ImGui::Text("Viweport Rectangle");
        ImGui::PushItemWidth(ImGui::GetWindowWidth() * 0.2);
        ImGui::DragFloat("X", &viewportX, 0.01f, 0.0f, 1.0f, "%.2f"); ImGui::SameLine(); ImGui::DragFloat("Y", &viewportY, 0.01f, 0.0f, 1.0f, "%.2f");
        ImGui::DragFloat("W", &viewportW, 0.01f, 0.0f, 1.0f, "%.2f"); ImGui::SameLine(); ImGui::DragFloat("H", &viewportH, 0.01f, 0.0f, 1.0f, "%.2f");
        ImGui::PopItemWidth();

        if (ImGui::Button("Set Main Camera")) {
            std::vector<std::shared_ptr<CameraComponent>> cameraComponentVec = GameObject::FindAnyObjectsByType<CameraComponent>();
            for (auto& cam : cameraComponentVec) {
                cam->isMainCamera = false;
            }
            isMainCamera = true;
        }
    }

    void CameraComponent::OnDrawGizmos()
    {
        auto& transform = GetGameObject()->transform;
        Vector3 position = transform->GetWorldPosition();
        Quaternion rotation = transform->GetWorldRotation();

        Gizmos::color = Color::white;
        Gizmos::matrix = Matrix4x4::TRS(position, rotation, Vector3::one);
        if (camera.GetProjectionType() == Camera::ProjectionType::Orthographic)
        {
            float h = camera.GetOrthographicSize() * 2.0f;
            float w = h * camera.GetAspectRatio();
            float n = camera.GetNearPlane(), f = camera.GetFarPlane();
            Gizmos::DrawWireCube(Vector3(0, 0, -(n + f) * 0.5f), Vector3(w, h, f - n));
        }
        else Gizmos::DrawFrustum(Vector3::zero, camera.GetFieldOfView(), camera.GetNearPlane(), camera.GetFarPlane(), camera.GetAspectRatio());
    }

    Matrix4x4 CameraComponent::GetViewMatrix() const
    {
        return camera.ViewFromTransform(GetGameObject()->transform->GetWorldMatrix());
    }

    void CameraComponent::UpdateFrsutum(const Matrix4x4& view, const Matrix4x4& projection) {
        //Gribb & Hartmann method 
        Matrix4x4 viewProjMat = projection * view;
        frustum.SetNearFace(viewProjMat.GetRow4(3) + viewProjMat.GetRow4(2));
        frustum.SetFarFace(viewProjMat.GetRow4(3) - viewProjMat.GetRow4(2));
        frustum.SetRightFace(viewProjMat.GetRow4(3) - viewProjMat.GetRow4(0));
        frustum.SetLeftFace(viewProjMat.GetRow4(3) + viewProjMat.GetRow4(0));
        frustum.SetTopFace(viewProjMat.GetRow4(3) - viewProjMat.GetRow4(1));
        frustum.SetBottomFace(viewProjMat.GetRow4(3) + viewProjMat.GetRow4(1));
    }
}