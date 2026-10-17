#pragma once

#include <vector>
#include <memory>
#include <string>

#include "WindowsManager.h"
#include "Console.h"
#include "SceneWindow.h"
#include <Interfaces/Module.h>

class WindowsManagerSystem : public Module
{
public:
    static WindowsManagerSystem* instance;
    static WindowsManagerSystem* Get()
    {
        return instance;
    }

    WindowsManagerSystem();
    ~WindowsManagerSystem();

    // To Draw all the windows
    void PostUpdate(float dt) override;

	// Draw the menu checkboxes for all the windows
    void DrawMenuCheckboxes();

    // To get a window by name
    WindowsManager* GetWindowByName(const std::string& name);

    // To get the console window
    Console* GetConsole();
    SceneWindow& GetScene();

private:
    std::vector<std::unique_ptr<WindowsManager>> windows;
    Console* console = nullptr;
};