#include "Config.h"
#include "SceneWindow.h"
#include "WindowRegistry.h"
#include "Camera/SceneCameraContoller.h"
#include "PrintLog/Log.h"
#include "Utility/SelectionManager.h"

#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_opengl3.h"
#include "imgui_internal.h"
#include "ImGuizmo.h"

#include <glm/gtc/type_ptr.hpp>
#include <glad/glad.h>

SceneWindow::SceneWindow()
{
	this->name = "Scene";
    gizmoType = ImGuizmo::OPERATION::TRANSLATE;
    mode = ImGuizmo::MODE::LOCAL;
}

void SceneWindow::DrawWindow()
{
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_MenuBar;
    if (ImGuizmo::IsOver() || ImGuizmo::IsUsing()) flags |= ImGuiWindowFlags_NoMove;

    // Creates the scene window
    if (ImGui::Begin("Scene", nullptr, flags))
    {
        // Get the current scene size
        ImVec2 newSceneWindowSize = ImGui::GetContentRegionAvail();

        if (newSceneWindowSize.x > 0 && newSceneWindowSize.y > 0 &&
            (newSceneWindowSize.x != sceneWindowSize.x || newSceneWindowSize.y != sceneWindowSize.y))
        {
            sceneWindowSize = newSceneWindowSize;
            sceneCamera.SetViewportSize(sceneWindowSize.x, sceneWindowSize.y);
            shouldRefresh = true;
        }

        // Update camera matrices
        viewMatrix = sceneCamera.GetViewMatrix();
        projectionMatrix = sceneCamera.GetProjectionMatrix();

        // Update camera only when interacting with Scene
        if (ImGui::IsWindowHovered())
        {
            ImGuiIO& io = ImGui::GetIO();

            CameraInput input;
            input.mouseDelta = Vector2(io.MouseDelta.x, io.MouseDelta.y);
            input.wheel = io.MouseWheel;
            input.orbit = io.KeyAlt && ImGui::IsMouseDown(ImGuiMouseButton_Left);
            input.pan = ImGui::IsMouseDown(ImGuiMouseButton_Middle);

            sceneCamera.Update(input, Config::dt / 1000.0f); // Convert dt from milliseconds to seconds

            //Select Object
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGuizmo::IsUsing()) PickingPhase();
        }        

        // Get the current cursor position and the available content region size for the scene window
        ImVec2 cursorScreenPos = ImGui::GetCursorScreenPos();

        ImGui::Image(fbo.RENDER_TO_TEXTURE_ID, newSceneWindowSize, ImVec2(0, 1), ImVec2(1, 0));

        const auto& selection = SelectionManager::Get().GetSelection();

        if (!selection.empty())
        {
            glDisable(GL_DEPTH_TEST);

            ImGuizmo::SetRect(cursorScreenPos.x, cursorScreenPos.y, newSceneWindowSize.x, newSceneWindowSize.y);
            ImGuizmo::SetDrawlist();

            Matrix4x4 gizmoMat;
            if (selection.size() == 1)
            {
				// TODO: If has parent, the gizmo will have to work with GetWorldMatrix() instead of GetLocalMatrix()
                gizmoMat = selection[0]->transform->GetLocalMatrix();
            }
            else
            {
                Vector3 center = Vector3::zero;
                for (const auto& obj : selection)
                    center += obj->transform->position;

                gizmoMat = Matrix4x4::Translate(center / static_cast<float>(selection.size()));
            }

            const Matrix4x4 before = gizmoMat;

            ImGuizmo::Manipulate(viewMatrix.data(), projectionMatrix.data(), (ImGuizmo::OPERATION)gizmoType, (ImGuizmo::MODE)mode, gizmoMat.data());

            if (ImGuizmo::IsUsing())
            {
                const Matrix4x4 delta = gizmoMat * before.Inverse();

                for (const auto& obj : selection)
                {
                    Vector3 position, scale;
                    Quaternion rotation;
                    (delta * obj->transform->GetLocalMatrix()).Decompose(position, rotation, scale);

                    obj->transform->position = position;
                    obj->transform->scale = scale;
                    obj->transform->SetRotation(rotation);
                }
            }
        }
        glEnable(GL_DEPTH_TEST);
    }
    ImGui::End();
}


void SceneWindow::BeginRender()
{
    if (fbo.FBO_ID == 0 || shouldRefresh)
    {
        CreateFBO((int)sceneWindowSize.x, (int)sceneWindowSize.y, fbo);
        shouldRefresh = false;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, fbo.FBO_ID);
    glViewport(0, 0, (int)sceneWindowSize.x, (int)sceneWindowSize.y);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_STENCIL_TEST);
    glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    
}

void SceneWindow::EndRender() 
{
    glDisable(GL_STENCIL_TEST);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void SceneWindow::PickingPhase()
{
    float x = (2.0f * ImGui::GetMousePos().x) / sceneWindowSize.x - 1.0f;
    float y = 1.0f - (2.0f * ImGui::GetMousePos().y) / sceneWindowSize.y;
    float z = 1.0f;
    Vector3 rayNds = Vector3(x, y, z);

    Vector4 rayClip = Vector4(rayNds.x, rayNds.y, -1.0, 1.0);

    Vector4 rayEye = projectionMatrix.Inverse().MultiplyVector4(rayClip);

    rayEye = Vector4(rayEye.x, rayEye.y, -1.0, 0.0);

    Vector4 rayWor4 = viewMatrix.Inverse().MultiplyVector4(rayEye);
    Vector3 rayWor = Vector3(rayWor4.x, rayWor4.y, rayWor4.z);
    rayWor = rayWor.normalized();

    
}

// Auto-registration of the SceneWindow in the WindowRegistry
namespace
{
    bool registered = WindowRegistry::Register([]() -> std::unique_ptr<WindowsManager> { return std::make_unique<SceneWindow>(); });
}