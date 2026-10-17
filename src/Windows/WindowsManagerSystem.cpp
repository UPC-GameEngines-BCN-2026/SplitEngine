#include "WindowsManagerSystem.h"
#include "WindowRegistry.h"

#include <algorithm>
#include <imgui.h>

WindowsManagerSystem* WindowsManagerSystem::instance = new WindowsManagerSystem();

WindowsManagerSystem::WindowsManagerSystem()
{
    for (auto& factory : WindowRegistry::GetFactories())
    {
        windows.push_back(factory());
    }
}

WindowsManagerSystem::~WindowsManagerSystem()
{
    windows.clear();
}

void WindowsManagerSystem::PostUpdate(float dt)
{
    for (auto& window : windows)
    {
        if (window->showWindow)
            window->DrawWindow();
    }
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

Console* WindowsManagerSystem::GetConsole() { return static_cast<Console*>(GetWindowByName("Console")); }

SceneWindow& WindowsManagerSystem::GetScene() { return static_cast<SceneWindow&>(*GetWindowByName("Scene")); }