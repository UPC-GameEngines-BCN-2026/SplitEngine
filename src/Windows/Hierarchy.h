#pragma once

#include <iostream>
#include <vector>
#include "imgui.h"
#include "PrintLog/LogEntry.h"
#include "WindowsManager.h"
//#include "GameObjects/GameObjectManager.h"
#include "Scene/Scene.h"

// He creado la ventana de la jerarquía porque me daba tock que no estuviera xd
class Hierarchy : public WindowsManager 
{
public:
    Hierarchy();

    void SetScene(std::shared_ptr<Scene> scene);

    void DrawWindow() override;

private:

    std::shared_ptr<Scene> scene;
};