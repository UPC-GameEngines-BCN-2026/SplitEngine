#include "GameWindow.h"
#include "WindowRegistry.h"

#include <glad/glad.h>
#include <SDL3/SDL.h>

GameWindow::GameWindow()
{
    this->name = "Game";
}

void GameWindow::DrawWindow()
{
    if (!ImGui::Begin("Game")) 
    {
        ImVec2 newGameWindowSize = ImGui::GetContentRegionAvail();

        if (newGameWindowSize.x > 0 && newGameWindowSize.y > 0 &&
            (gameWindowSize.x != gameWindowSize.x || newGameWindowSize.y != newGameWindowSize.y))
        {
            gameWindowSize = newGameWindowSize;
            mainCamera->camera.SetAspectRatio(gameWindowSize.x / gameWindowSize.y);
            CreateFBO((int)gameWindowSize.x, (int)gameWindowSize.y, fbo);
        }

        // glm::mat4 gameView = mainCamera->GetViewMatrix() // Put the transform of the camera
        // glm::mat4 gameProjection = mainCamera->camera.GetProjectionMatrix(); // crashea

        ImGui::Image(fbo.RENDER_TO_TEXTURE_ID, gameWindowSize, ImVec2(0, 1), ImVec2(1, 0));

        ImGui::End();
        return;
    }

    ImGui::End();
}

// Auto-registration of the GameWindow in the WindowRegistry
namespace
{
    bool registered = WindowRegistry::Register([]() -> std::unique_ptr<WindowsManager> { return std::make_unique<GameWindow>(); });
}