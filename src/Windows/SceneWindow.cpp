#include "SceneWindow.h"
#include "WindowRegistry.h"

#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_opengl3.h"
#include "imgui_internal.h"

#include <Camera/SceneCameraContoller.h>
#include "Config.h"
#include <glad/glad.h>
#include <Utility/Log.h>

SceneWindow::SceneWindow()
{
	this->name = "Scene";
}

void SceneWindow::DrawWindow()
{
    // Creates the scene window
    if (ImGui::Begin("Scene", nullptr))
    {
        ImVec2 sceneWindowSize(1920, 1080);

        // Get the current scene size
        ImVec2 newSceneWindowSize = ImGui::GetContentRegionAvail();

        if (newSceneWindowSize.x > 0 && newSceneWindowSize.y > 0 &&
            (newSceneWindowSize.x != sceneWindowSize.x || newSceneWindowSize.y != sceneWindowSize.y))
        {
            sceneWindowSize = newSceneWindowSize;
            sceneCamera.SetViewportSize(sceneWindowSize.x, sceneWindowSize.y);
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

        ImGui::Image(frameBufferObject.RENDER_TO_TEXTURE_ID, newSceneWindowSize, ImVec2(0, 1), ImVec2(1, 0));

        glDisable(GL_DEPTH_TEST);

        ImGuizmo::SetRect(cursorScreenPos.x, cursorScreenPos.y, newSceneWindowSize.x, newSceneWindowSize.y);
        ImGuizmo::SetDrawlist();
        ImGuizmo::Manipulate(glm::value_ptr(viewMatrix), glm::value_ptr(projectionMatrix), ImGuizmo::TRANSLATE, ImGuizmo::WORLD, glm::value_ptr(modelMatrix));

        glEnable(GL_DEPTH_TEST);
    }

    ImGui::End();
}

// Auto-registration of the SceneWindow in the WindowRegistry
namespace
{
    bool registered = WindowRegistry::Register([]() -> std::unique_ptr<WindowsManager> { return std::make_unique<SceneWindow>(); });
}