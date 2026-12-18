#include "WindowsManagerSystem.h"
#include "WindowRegistry.h"
#include "Modules/EngineClass.h"
#include "Camera/Frustum.h"

#include <algorithm>
#include <imgui.h>
#include "ThemeWindow.h"

namespace Editor
{
    bool WindowsManagerSystem::Init()
    {
        instance = this;

        for (auto& factory : WindowRegistry::GetFactories())
            windows.push_back(factory());

        console = static_cast<Console*>(GetWindowByName("Console"));
        sceneWindow = static_cast<SceneWindow*>(GetWindowByName("Scene"));
        gameWindow = static_cast<GameWindow*>(GetWindowByName("Game"));

        if (!sceneWindow || !gameWindow)
        {
            LOG_ERROR("WindowsManagerSystem: the Scene or Game window is not registered");
            return false;
        }

        Console* con = console;
        SetLogSink([con](int level, const std::string& msg)
            {
                if (!con) return;
                switch (level)
                {
                case 0: con->printInfo(msg); break;
                case 1: con->printWarning(msg); break;
                case 2: con->printError(msg); break;
                }
            });

        auto& windowModule = EngineClass::Get().windowModule;
        if (auto* config = GetWindowByName("Configuration"))
        {
            if (windowModule) config->SetWindow(windowModule->GetWindow());
        }

        auto themeWindow = static_cast<ThemeWindow*>(GetWindowByName("Theme"));
        themeWindow->LoadTheme();

        return true;
    }

    void WindowsManagerSystem::PostUpdate(float dt)
    {
        for (auto& window : windows)
        {
            if (window->showWindow)
                window->DrawWindow();
        }
    }

    void WindowsManagerSystem::EndFrame()
    {
        auto scene = EngineClass::Get().sceneManager->GetActiveScene();
        if (scene)
        {
            if (!gameWindow->HasCamera()) gameWindow->UpdateCamera();
            if (gameWindow->HasCamera()) gameWindow->GetMainCamera()->UpdateFrsutum(gameWindow->GetView(), gameWindow->GetProjection()); //should only be created on creating camera and when moving the camera

            const bool hasFrustum = sceneWindow->IsFrustumCullingEnabled() && gameWindow->HasCamera();

            sceneWindow->BeginRender();
            scene->Render(sceneWindow->GetView(), sceneWindow->GetProjection(), hasFrustum ? gameWindow->GetMainCamera()->GetFrustum() : nullptr);
            sceneWindow->EndRender();

            if (gameWindow->HasCamera())
            {
                gameWindow->BeginRender();
                scene->Render(gameWindow->GetView(), gameWindow->GetProjection(), gameWindow->GetMainCamera()->GetFrustum());
                gameWindow->EndRender();
            }
        }
    }

    void WindowsManagerSystem::Destroy()
    {
        Engine::SetLogSink(nullptr);

        console = nullptr;
        sceneWindow = nullptr;
        gameWindow = nullptr;

        windows.clear();
        instance = nullptr;
    }

    void WindowsManagerSystem::DrawMenuCheckboxes()
    {
        // Windows without category: are shown directly in the View menu, so they are always visible.
        for (auto& window : windows)
        {
            if (!window->showInViewMenu || !window->category.empty()) continue;

            std::string label = "Show/Hide " + window->name + " Window";
            ImGui::Checkbox(label.c_str(), &window->showWindow);
        }

        // Windows with category: are shown in a submenu, so we can group them by category and show them in the submenu.
        std::vector<std::string> categories;
        for (auto& window : windows)
        {
            // Chechs if the window should be shown in the View menu and has a category, and if the category is not already in the list of categories.
            if (window->showInViewMenu && !window->category.empty()
                && std::find(categories.begin(), categories.end(), window->category) == categories.end())
            {
                categories.push_back(window->category);
            }
        }
        std::sort(categories.begin(), categories.end());

        // Draw the submenus for each category
        for (auto& category : categories)
        {
            if (ImGui::BeginMenu(category.c_str()))
            {
                for (auto& window : windows)
                {
                    if (window->showInViewMenu && window->category == category)
                    {
                        std::string label = "Show/Hide " + window->name + " Window";
                        ImGui::Checkbox(label.c_str(), &window->showWindow);
                    }
                }
                ImGui::EndMenu();
            }
        }
    }

    WindowsManager* WindowsManagerSystem::GetWindowByName(const std::string& name)
    {
        for (auto& window : windows)
        {
            if (window->name == name)
                return window.get();
        }

        return nullptr;
    }
}