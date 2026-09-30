#include "Config.h"
#include "SceneWindow.h"
#include "WindowRegistry.h"
#include <Camera/SceneCameraContoller.h>

#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_opengl3.h"
#include "imgui_internal.h"
#include "ImGuizmo.h"

#include <glm/gtc/type_ptr.hpp>
#include <glad/glad.h>
#include <Utility/Log.h>

SceneWindow::SceneWindow()
{
	this->name = "Scene";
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

        glDisable(GL_DEPTH_TEST);

        ImGuizmo::SetRect(cursorScreenPos.x, cursorScreenPos.y, newSceneWindowSize.x, newSceneWindowSize.y);
        ImGuizmo::SetDrawlist();
        ImGuizmo::Manipulate(glm::value_ptr(viewMatrix), glm::value_ptr(projectionMatrix), ImGuizmo::TRANSLATE, ImGuizmo::WORLD, glm::value_ptr(modelMatrix));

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

void SceneWindow::EndRender() { glBindFramebuffer(GL_FRAMEBUFFER, 0); }

//void SceneWindow::CreateFBO(int width, int height)
//{
//    // Create frame buffer object if it didnt exist
//    if (fbo.FBO_ID == 0)
//    {
//        // Create FrameBuffer objects
//        glGenFramebuffers(1, &fbo.FBO_ID);
//        glBindFramebuffer(GL_FRAMEBUFFER, fbo.FBO_ID);
//
//        glGenTextures(1, &fbo.RENDER_TO_TEXTURE_ID);
//        glBindTexture(GL_TEXTURE_2D, fbo.RENDER_TO_TEXTURE_ID);
//
//        glGenRenderbuffers(1, &fbo.RBO_DEPTH_STENCIL_ID);
//        glBindRenderbuffer(GL_RENDERBUFFER, fbo.RBO_DEPTH_STENCIL_ID);
//
//        // Setup texture filtering params
//        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
//        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
//
//        // Attach color + depth&stencil buffers
//        // We can attach more than one color fragment shader output simultanously. For our purpose, we only attach one. 
//        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fbo.RENDER_TO_TEXTURE_ID, 0);
//        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, fbo.RBO_DEPTH_STENCIL_ID);
//    }
//
//    // Bind Render to Texture for resizing
//    glBindTexture(GL_TEXTURE_2D, fbo.RENDER_TO_TEXTURE_ID);
//    // glTexImage2D only reallocates color data within GPU memory inside existing ID
//    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
//
//    // Bind Depth&Stencil for resizing
//    glBindRenderbuffer(GL_RENDERBUFFER, fbo.RBO_DEPTH_STENCIL_ID);
//    // glRenderbufferStorage only reallocates depth&stencil data within GPU memory inside existing ID
//    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height);
//
//    // Validation for creation/reuse of frame buffer
//    glBindFramebuffer(GL_FRAMEBUFFER, fbo.FBO_ID);
//    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
//    {
//        LOG_ERROR("Frame buffer incomplete");
//    }
//    glBindFramebuffer(GL_FRAMEBUFFER, 0);
//}

// Auto-registration of the SceneWindow in the WindowRegistry
namespace
{
    bool registered = WindowRegistry::Register([]() -> std::unique_ptr<WindowsManager> { return std::make_unique<SceneWindow>(); });
}