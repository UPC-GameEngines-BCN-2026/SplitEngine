#include "Hierarchy.h"
#include "WindowRegistry.h"

#include <algorithm>

#include "Config.h"
#include "GameObjects/Cube.h"

Hierarchy::Hierarchy() 
{
    this->name = "Hierarchy";
}

void Hierarchy::DrawWindow() 
{
    if (!showWindow) return;
    if (!ImGui::Begin("Hierarchy")) 
    {
       
        ImGui::End();
        return;
    }
    if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) ImGui::OpenPopup("my_toggle_popup");
        if (ImGui::BeginPopup("my_toggle_popup"))
        {
            if (ImGui::BeginMenu("Create 3D Shape"))
            {
                if (ImGui::Button("Cube")) {
                   /* std::shared_ptr<Cube> cube = std::make_shared<Cube>();
                    cube->CreateCube(Config::shaderProgram, 4.0f, 1.0f, 2.0f, { 0.0f,0.0f,0.7f });
                    gameObjectManager->AddGameObject(cube);*/
                }
                if (ImGui::Button("Sphere"));
                if (ImGui::Button("Plane"));
                if (ImGui::Button("Capsule"));
                if (ImGui::Button("Cilynder"));
                ImGui::EndMenu();
            }
        ImGui::EndPopup();
    }

    ImGui::End();
}

// Auto-registration of the Hierarchy in the WindowRegistry
namespace
{
    bool registered = WindowRegistry::Register([]() -> std::unique_ptr<WindowsManager> { return std::make_unique<Hierarchy>(); });
}