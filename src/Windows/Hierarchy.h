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

private:
    SDL_Window* window = nullptr;

    std::list<std::shared_ptr<GameObject>>* gameObjectList;
    std::vector<uint64_t> objectIDs;
};