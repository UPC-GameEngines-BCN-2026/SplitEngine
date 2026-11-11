#include "GameWindow.h"
#include "WindowRegistry.h"
#include <Components/CameraComponent.h>
#include <Scene/SceneManager.h>

#include <glad/glad.h>
#include <SDL3/SDL.h>

#include "Font/IconsMaterialDesign.h"

#include <Utility/Gizmos.h>
#include "GizmoWindow.h"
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
        DrawGameMenuBar();
        UpdateCamera();

        // If there is no camera, black screen with a text
        if (!HasCamera())
        {
            const char* noCameraText = "No Camera in Scene";

            float windowWidth = ImGui::GetWindowSize().x;
            float textWidth = ImGui::CalcTextSize(noCameraText).x;

            ImGui::SetCursorPosX((windowWidth - textWidth) * 0.5f);
            ImGui::Text(noCameraText);

            ImGui::End();
            return;
        }

        ImVec2 newGameWindowSize = ImGui::GetContentRegionAvail();

        if (newGameWindowSize.x > 0 && newGameWindowSize.y > 0 &&
            (newGameWindowSize.x != gameWindowSize.x || newGameWindowSize.y != gameWindowSize.y))
        {
            gameWindowSize = Vector2(newGameWindowSize.x, newGameWindowSize.y);
            if (HasCamera()) mainCamera->SetAspectRatio(gameWindowSize.x / gameWindowSize.y);
            shouldRefresh = true;
        }        

        ImGui::Image(fbo.RENDER_TO_TEXTURE_ID, newGameWindowSize, ImVec2(0, 1), ImVec2(1, 0));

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
    if (showGizmos)
    {
        SceneManager::Get().GetActiveScene()->DrawGizmos();
        Gizmos::Flush(mainCamera->GetViewMatrix(), mainCamera->GetProjectionMatrix());
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void GameWindow::UpdateCamera()
{
    if (!HasCamera() || !mainCamera->GetGameObject())
    {
        mainCamera = GameObject::FindAnyObjectByType<CameraComponent>();
        if (mainCamera) mainCamera->SetAspectRatio(gameWindowSize.x / gameWindowSize.y);
    }
}

Matrix4x4 GameWindow::GetView() const
{
    return mainCamera ? mainCamera->GetViewMatrix() : Matrix4x4::identity;
}

Matrix4x4 GameWindow::GetProjection() const
{
    return mainCamera ? mainCamera->GetProjectionMatrix() : Matrix4x4::identity;
}

void GameWindow::DrawGameMenuBar()
{
    if (ImGui::BeginMenuBar())
    {
        const ImGuiStyle& style = ImGui::GetStyle();
        float iconW = ImGui::CalcTextSize("GIZMOS").x;
        ImGui::SetCursorPosX(ImGui::GetWindowWidth() - iconW - style.ItemSpacing.x * 2.0f - style.WindowPadding.x);

        ImGui::MenuItem("GIZMOS", nullptr, &showGizmos);

        ImGui::EndMenuBar();
    }
}

// Auto-registration of the GameWindow in the WindowRegistry
namespace
{
    bool registered = WindowRegistry::Register([]() -> std::unique_ptr<WindowsManager> { return std::make_unique<GameWindow>(); });
}