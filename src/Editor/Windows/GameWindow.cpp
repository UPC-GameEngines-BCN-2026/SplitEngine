#include "GameWindow.h"
#include "WindowRegistry.h"
#include <Components/CameraComponent.h>
#include <Scene/SceneManager.h>

//#include <GameObjects/GameObjectManager.h>

#include <glad/glad.h>
#include <SDL3/SDL.h>

#include "ImGuizmo.h"
#include <Input/Input.h>

GameWindow::GameWindow()
{
    this->name = "Game";
}

void GameWindow::DrawWindow()
{
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_MenuBar;
    if (ImGuizmo::IsOver() || ImGuizmo::IsUsing()) flags |= ImGuiWindowFlags_NoMove;

    if (ImGui::Begin("Game", nullptr, flags)) 
    {
        UpdateCamera();

        ImVec2 newGameWindowSize = ImGui::GetContentRegionAvail();

        if (newGameWindowSize.x > 0 && newGameWindowSize.y > 0 &&
            (newGameWindowSize.x != gameWindowSize.x || newGameWindowSize.y != gameWindowSize.y))
        {
            gameWindowSize = Vector2(newGameWindowSize.x, newGameWindowSize.y);
            if (mainCamera) mainCamera->SetAspectRatio(gameWindowSize.x / gameWindowSize.y);
            shouldRefresh = true;
        }        

        ImGui::Image(fbo.RENDER_TO_TEXTURE_ID, newGameWindowSize, ImVec2(0, 1), ImVec2(1, 0));

        // If there is no camera, black screen with a text
        if (!mainCamera)
        {
            ImGui::Text("No Camera in Scene");
            LOG("No camera");
        }

        glEnable(GL_DEPTH_TEST);
    }

    ImGui::End();
}

void GameWindow::BeginRender()
{
    if (fbo.FBO_ID == 0 || shouldRefresh)
    {
        CreateFBO((int)gameWindowSize.x, (int)gameWindowSize.y, fbo);
        shouldRefresh = false;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, fbo.FBO_ID);
    glViewport(0, 0, (int)gameWindowSize.x, (int)gameWindowSize.y);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_STENCIL_TEST);
    glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
}

void GameWindow::EndRender()
{
    glDisable(GL_STENCIL_TEST);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void GameWindow::UpdateCamera()
{
    if (!mainCamera || !mainCamera->GetGameObject())
    {
        mainCamera = GameObject::FindAnyObjectByType<CameraComponent>();
        if (mainCamera) mainCamera->SetAspectRatio(gameWindowSize.x / gameWindowSize.y);
    }
}

const Matrix4x4& GameWindow::GetView() const
{
    return /*mainCamera ?*/ mainCamera->GetViewMatrix()/* : Matrix4x4::identity*/;
}

const Matrix4x4& GameWindow::GetProjection() const
{
    return/* mainCamera ? */mainCamera->GetProjectionMatrix()/* : Matrix4x4::identity*/;
}

// Auto-registration of the GameWindow in the WindowRegistry
namespace
{
    bool registered = WindowRegistry::Register([]() -> std::unique_ptr<WindowsManager> { return std::make_unique<GameWindow>(); });
}