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

        // Update camera only when interacting with Scene
        if (ImGui::IsWindowHovered())
        {
            ImGuiIO& io = ImGui::GetIO();

            CameraInput input;
            input.mouseDelta = glm::vec2(io.MouseDelta.x, io.MouseDelta.y);
            input.wheel = io.MouseWheel;
            input.orbit = io.KeyAlt && ImGui::IsMouseDown(ImGuiMouseButton_Left);
            input.pan = ImGui::IsMouseDown(ImGuiMouseButton_Middle);

            sceneCamera.Update(input, Config::dt / 1000.0f); // Convert dt from milliseconds to seconds
        }

        // Update camera matrices
        viewMatrix = sceneCamera.GetViewMatrix();
        projectionMatrix = sceneCamera.GetProjectionMatrix();

        // Get the current cursor position and the available content region size for the scene window
        ImVec2 cursorScreenPos = ImGui::GetCursorScreenPos();

        ImGui::Image(fbo.RENDER_TO_TEXTURE_ID, newSceneWindowSize, ImVec2(0, 1), ImVec2(1, 0));

        if (SelectionManager::Get().GetSelection().size() > 0);
        {
            glDisable(GL_DEPTH_TEST);

            ImGuizmo::SetRect(cursorScreenPos.x, cursorScreenPos.y, newSceneWindowSize.x, newSceneWindowSize.y);
            ImGuizmo::SetDrawlist();

            glm::mat4 currentObjectMat(0);

            for (int i = 0; i < SelectionManager::Get().GetSelection().size(); ++i) {
                currentObjectMat += SelectionManager::Get().GetSelection()[i]->transform->GetLocalMatrix();
            }

            ImGuizmo::Manipulate(glm::value_ptr(viewMatrix), glm::value_ptr(projectionMatrix), (ImGuizmo::OPERATION)gizmoType, (ImGuizmo::MODE)mode, glm::value_ptr(currentObjectMat));

            if (ImGuizmo::IsUsing()) {
                for (int i = 0; i < SelectionManager::Get().GetSelection().size(); ++i) {
                    glm::vec3 rotation, scale;

                    //translation
                    SelectionManager::Get().GetSelection()[i]->transform->position = glm::vec3(currentObjectMat[3]);

                    //scale
                    scale.x = glm::length(glm::vec3(currentObjectMat[0]));
                    scale.y = glm::length(glm::vec3(currentObjectMat[1]));
                    scale.z = glm::length(glm::vec3(currentObjectMat[2]));
                    SelectionManager::Get().GetSelection()[i]->transform->scale = scale;

                    //rotation
                    const glm::vec3 left = glm::normalize(glm::vec3(currentObjectMat[0])); // Normalized left axis
                    const glm::vec3 up = glm::normalize(glm::vec3(currentObjectMat[1])); // Normalized up axis
                    const glm::vec3 forward = glm::normalize(glm::vec3(currentObjectMat[2])); // Normalized forward axis

                    // Obtain the "unscaled" transform matrix
                    glm::mat4 m(0.0f);
                    m[0][0] = left.x;
                    m[0][1] = left.y;
                    m[0][2] = left.z;

                    m[1][0] = up.x;
                    m[1][1] = up.y;
                    m[1][2] = up.z;

                    m[2][0] = forward.x;
                    m[2][1] = forward.y;
                    m[2][2] = forward.z;

                    glm::vec3 rot;
                    rot.x = atan2f(m[1][2], m[2][2]);
                    rot.y = atan2f(-m[0][2], sqrtf(m[1][2] * m[1][2] + m[2][2] * m[2][2]));
                    rot.z = atan2f(m[0][1], m[0][0]);
                    rot = glm::degrees(rot); // Convert to degrees
                    SelectionManager::Get().GetSelection()[i]->transform->rotation = rot;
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

// Auto-registration of the SceneWindow in the WindowRegistry
namespace
{
    bool registered = WindowRegistry::Register([]() -> std::unique_ptr<WindowsManager> { return std::make_unique<SceneWindow>(); });
}