#include "GameWindow.h"
#include "WindowRegistry.h"

#include <GameObjects/GameObjectManager.h>
#include <Scene/Scene.h>

#include <glad/glad.h>
#include <SDL3/SDL.h>
#include <Camera/CameraComponent.h>
#include "ImGuizmo.h"

// Temporal until having a class accessible throw the windows
//extern std::shared_ptr<GameObjectManager> gameObjectManager;
extern std::shared_ptr<Scene> scene;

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
        ImVec2 newGameWindowSize = ImGui::GetContentRegionAvail();

        if (newGameWindowSize.x > 0 && newGameWindowSize.y > 0 &&
            (newGameWindowSize.x != gameWindowSize.x || newGameWindowSize.y != gameWindowSize.y))
        {
            gameWindowSize = newGameWindowSize;
            shouldRefresh = true;
        }

        if (fbo.RENDER_TO_TEXTURE_ID != 0)
        {
            ImGui::Image(fbo.RENDER_TO_TEXTURE_ID, gameWindowSize, ImVec2(0, 1), ImVec2(1, 0));
        }

        // If there is no camera, black screen with a text
        if (!hasCamera)
        {
            ImGui::Text("No Camera in Scene");
        }

        ImGui::End();
        return;
    }

    ImGui::End();
}

void GameWindow::Render()
{
    if (fbo.FBO_ID == 0 || shouldRefresh)
    {
        CreateFBO((int)gameWindowSize.x, (int)gameWindowSize.y, fbo);
        shouldRefresh = false;
    }

    std::shared_ptr<CameraComponent> camera = scene ? scene->GetMainCamera() : nullptr;
    hasCamera = (camera != nullptr);

    glBindFramebuffer(GL_FRAMEBUFFER, fbo.FBO_ID);
    glViewport(0, 0, (int)gameWindowSize.x, (int)gameWindowSize.y);
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    if (camera)
    {
        camera->SetAspectRatio(gameWindowSize.x / gameWindowSize.y);
        scene->Render(camera->GetViewMatrix(), camera->GetProjectionMatrix());
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

// Auto-registration of the GameWindow in the WindowRegistry
namespace
{
    bool registered = WindowRegistry::Register([]() -> std::unique_ptr<WindowsManager> { return std::make_unique<GameWindow>(); });
}