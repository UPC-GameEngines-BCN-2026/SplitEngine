#pragma once

#include <vector>
#include <memory>
#include <string>

#include "WindowsManager.h"
#include "Console.h"
#include "SceneWindow.h"
#include <Modules/Module.h>
#include "GameWindow.h"

namespace Editor
{
    using namespace Engine;

    class WindowsManagerSystem : public Module
    {
    public:
        static inline WindowsManagerSystem* instance = nullptr;
        static WindowsManagerSystem* Get()
        {
            return instance;
        }

        bool Init() override;
        void PostUpdate(float dt) override;
        void EndFrame() override;
        void Destroy() override;

        // Draw the menu checkboxes for all the windows
        void DrawMenuCheckboxes();

        // To get a window by name
        WindowsManager* GetWindowByName(const std::string& name);

        Console* GetConsole() { return console; }
        SceneWindow& GetScene() { return *sceneWindow; }
        GameWindow& GetGame() { return *gameWindow; }

    private:
        std::vector<std::unique_ptr<WindowsManager>> windows;

        Console* console = nullptr;
        SceneWindow* sceneWindow = nullptr;
        GameWindow* gameWindow = nullptr;
    };
}