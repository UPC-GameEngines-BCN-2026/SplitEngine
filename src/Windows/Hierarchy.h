#pragma once

#include <iostream>
#include <vector>
#include "imgui.h"
#include "PrintLog/LogEntry.h"
#include "WindowsManager.h"
#include "./GameObjects/GameObjectManager.h"

// He creado la ventana de la jerarquía porque me daba tock que no estuviera xd
class Hierarchy : public WindowsManager 
{
public:
    Hierarchy();

    void DrawWindow() override;
    void SetWindow(SDL_Window* w) { window = w; }

public:
    std::shared_ptr<GameObjectManager> gameObjectManager; //temporal para probar hasta que haya escenas


private:
    SDL_Window* window = nullptr;
};