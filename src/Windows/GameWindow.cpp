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