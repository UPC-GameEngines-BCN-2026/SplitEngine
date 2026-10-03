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
    std::shared_ptr<Scene> scene;
    uint64_t selectedID;

    //std::unordered_map<uint64_t, std::shared_ptr<GameObject>>* gameObjects; //reference to map of game objects of the current scene
    //std::vector<std::pair<uint64_t, std::string>>* objectIDs; //reference to vector with pairs of id and name of game objects of the current scene
};