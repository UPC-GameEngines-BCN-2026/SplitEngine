#pragma once

#include <string>
#include <SDL3/SDL.h>
#include <imgui.h>
#include "Math/Vector2.h"

namespace Editor
{
    class WindowsManager
    {
    public:
        WindowsManager() = default;
        virtual ~WindowsManager() = default;

        virtual void DrawWindow() = 0;
        virtual void SetWindow(SDL_Window*) {};
        virtual float GetBrightness() const { return 1.0f; }
        // Necessary for Drag&Drop behaviour
        virtual bool IsInsideWindow(Engine::Vector2 pos) { return false; };

    public:
        bool showWindow = true;

        // If its false, the window will not appear in the View menu, but can still be opened programmatically.
        bool showInViewMenu = true;

        // If empty, the window will appear in the top level of the View menu. If not empty, it will be grouped under a submenu with this name.
        std::string category;
        std::string name;

    };
}