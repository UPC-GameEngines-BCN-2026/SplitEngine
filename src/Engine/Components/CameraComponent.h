#pragma once

#include "Component/Component.h"
#include "Camera/Camera.h"
#include <Utility/Json.h>

#include "Math/Matrix4x4.h"
#include "Camera/Frustum.h"

namespace Engine
{
    class CameraComponent : public Component
    {
    public:
        Camera camera;

        void DrawInspectorFields() override;
        void OnDrawGizmos() override;

        void SetAspectRatio(float a) { camera.SetAspectRatio(a); }

        Matrix4x4 GetProjectionMatrix() const { return camera.GetProjectionMatrix(); }
        Matrix4x4 GetViewMatrix() const; // Gets the world matrix
        std::shared_ptr<Frustum> GetFrustum() const { std::shared_ptr<Frustum> f = std::make_shared<Frustum>(frustum); return f; }

        void UpdateFrsutum(const Matrix4x4& view, const Matrix4x4& projection);

        float viewportX = 1.0f, viewportY = 1.0f, viewportW = 0.0f, viewportH = 0.0f;
        bool isMainCamera = false;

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
            {"isMainCamera", camera.isMainCamera},
            {"viewportX", camera.viewportX},
            {"viewportY", camera.viewportY},
            {"viewportW", camera.viewportW},
            {"viewportH", camera.viewportH},
        };
    }

    inline void from_json(const json& j, CameraComponent& camera)
    {
        camera.camera.SetProjectionType(j["projectionType"]);
        camera.camera.SetFieldOfView(j["fieldOfView"]);
        camera.camera.SetClipPlanes(j["nearPlane"], j["farPlane"]);
        camera.camera.SetOrthographicSize(j["orthographicSize"]);
        camera.camera.SetAspectRatio(j["aspectRatio"]);
        camera.isMainCamera = j.value("isMainCamera", false);
        camera.viewportX = j.value("viewportX", camera.viewportX);
        camera.viewportY = j.value("viewportY", camera.viewportY);
        camera.viewportW = j.value("viewportW", camera.viewportW);
        camera.viewportH = j.value("viewportH", camera.viewportH);
    }
}