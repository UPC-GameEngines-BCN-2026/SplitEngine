#pragma once

#include <vector>
#include <memory>
#include <string>

#include "WindowsManager.h"
#include "Console.h"

class WindowsManagerSystem
{
public:
    WindowsManagerSystem();
    ~WindowsManagerSystem();

    // To Draw all the windows
    void DrawWindows();

	// Draw the menu checkboxes for all the windows
    void DrawMenuCheckboxes();

    // To get a window by name
    WindowsManager* GetWindow(const std::string& name);

    // To get the console window
    Console* GetConsole();

private:
    std::vector<std::unique_ptr<WindowsManager>> windows;
    Console* console = nullptr;
};