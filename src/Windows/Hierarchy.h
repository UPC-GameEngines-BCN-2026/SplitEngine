#pragma once

#include <iostream>
#include <vector>
#include "imgui.h"
#include "PrintLog/LogEntry.h"
#include "WindowsManager.h"
//#include "GameObjects/GameObjectManager.h"
#include "Scene/Scene.h"

// He creado la ventana de la jerarqu�a porque me daba tock que no estuviera xd
class Hierarchy : public WindowsManager 
{
public:
    Hierarchy();

    void SetScene(std::shared_ptr<Scene> scene);

    void DrawWindow() override;

private:
    SDL_Window* window = nullptr;

    std::unordered_map<uint64_t, std::shared_ptr<GameObject>>* gameObjects;
    std::vector<std::pair<uint64_t,std::string>> objectIDs;
    std::shared_ptr<Scene> scene;
};