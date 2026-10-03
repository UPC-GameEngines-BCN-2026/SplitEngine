#include "Hierarchy.h"
#include "WindowRegistry.h"

#include <algorithm>

#include "Config.h"
#include "Windows/GameWindow.h"

#include "GameObjects/Cube.h"
#include "GameObjects/Sphere.h"
#include "GameObjects/Cilynder.h"
#include "GameObjects/Capsule.h"
#include "GameObjects/Plane.h"
#include <Scene/SceneManager.h>

Hierarchy::Hierarchy() 
{
    this->name = "Hierarchy";
   
}

void Hierarchy::SetScene(std::shared_ptr<Scene> scene)
{
    //this->scene = scene; se le está pasando ninguna referencia
}

void Hierarchy::DrawWindow() 
{
    if (!showWindow) return;
    if (scene == NULL || scene != SceneManager::GetActiveScene()) scene = SceneManager::GetActiveScene(); //de momento
    //*objectIDs = SceneManager::GetActiveScene()->objectIDs; //habría que pasarle la lista desde scene cada vez que se actualice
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
            if (ImGui::Button("Cube")) { //generalizar creaci�n de formas (shape class con todos los "Create"?)
                std::shared_ptr<Cube> cube = std::make_shared<Cube>();
                cube->CreateCube(Config::shaderProgram);
                cube->Start();
                scene->AddGameObject(cube);
            }
            if (ImGui::Button("Sphere")) {
                std::shared_ptr<Sphere> sphere = std::make_shared<Sphere>();
                sphere->CreateSphere(Config::shaderProgram);
                sphere->Start();
                scene->AddGameObject(sphere);
            }
            if (ImGui::Button("Plane")) {
                std::shared_ptr<Plane> plane = std::make_shared<Plane>();
                plane->CreatePlane(Config::shaderProgram);
                plane->Start();
                scene->AddGameObject(plane);
            }
            if (ImGui::Button("Capsule")) {
                std::shared_ptr<Capsule> capsule = std::make_shared<Capsule>();
                capsule->CreateCapsule(Config::shaderProgram);
                capsule->Start();
                scene->AddGameObject(capsule);
            }
            if (ImGui::Button("Cilynder")) {
                std::shared_ptr<Cilynder> cilynder = std::make_shared<Cilynder>();
                cilynder->CreateCilynder(Config::shaderProgram);
                cilynder->Start();
                scene->AddGameObject(cilynder);
            }
            ImGui::EndMenu();

        }
        ImGui::EndPopup();
        }

        ImGui::PushItemFlag(ImGuiItemFlags_AllowDuplicateId, true);
        // Simple reordering
        for (int n = 0; n < scene->objectIDs.size(); n++)
        {
            std::pair<uint64_t, std::string> pair = scene->objectIDs[n];
            static int item_selected_idx = 0; // Here we store our selected data as an index.
            static bool item_highlight = false;
            int item_highlighted_idx = -1; // Here we store our highlighted data as an index.
            const bool is_selected = (item_selected_idx == n);
            if (ImGui::Selectable(pair.second.data(), is_selected))
                item_selected_idx = n;

            if (item_highlight && ImGui::IsItemHovered())
                item_highlighted_idx = n;

            // Set the initial focus when opening the combo (scrolling + keyboard navigation focus)
            if (is_selected)
                ImGui::SetItemDefaultFocus();

            if (ImGui::IsItemActive() && !ImGui::IsItemHovered())
            {
                int n_next = n + (ImGui::GetMouseDragDelta(0).y < 0.0f ? -1 : 1);
                if (n_next >= 0 && n_next < scene->objectIDs.size())
                {
                    scene->objectIDs[n] = scene->objectIDs[n_next];
                    scene->objectIDs[n_next] = pair;
                    ImGui::ResetMouseDragDelta();
                }
            }
        }

        ImGui::PopItemFlag();
        ImGui::End();
}

// Auto-registration of the Hierarchy in the WindowRegistry
namespace
{
    bool registered = WindowRegistry::Register([]() -> std::unique_ptr<WindowsManager> { return std::make_unique<Hierarchy>(); });
}