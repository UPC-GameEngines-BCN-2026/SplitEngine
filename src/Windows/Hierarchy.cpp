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

//extern std::shared_ptr<GameObjectManager> gameObjectManager;

Hierarchy::Hierarchy() 
{
    this->name = "Hierarchy";
   
}

void Hierarchy::SetScene(std::shared_ptr<Scene> scene)
{
    this->scene = scene;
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
            if (ImGui::BeginMenu("Create 3D Shape"))
            {
                if (ImGui::Button("Cube")) { //generalizar creaci�n de formas (shape class con todos los "Create"?)
                    std::shared_ptr<Cube> cube = std::make_shared<Cube>();
                    cube->CreateCube(Config::shaderProgram);
                    cube->Start();
                    SceneManager::GetActiveScene()->AddGameObject(cube);
                }
                if (ImGui::Button("Sphere")) {
                    std::shared_ptr<Sphere> sphere = std::make_shared<Sphere>();
                    sphere->CreateSphere(Config::shaderProgram);
                    sphere->Start();
                    SceneManager::GetActiveScene()->AddGameObject(sphere);
                }
                if (ImGui::Button("Plane")) {
                    std::shared_ptr<Plane> plane = std::make_shared<Plane>();
                    plane->CreatePlane(Config::shaderProgram);
                    plane->Start();
                    SceneManager::GetActiveScene()->AddGameObject(plane);
                }
                if (ImGui::Button("Capsule")) {
                    std::shared_ptr<Capsule> capsule = std::make_shared<Capsule>();
                    capsule->CreateCapsule(Config::shaderProgram);
                    capsule->Start();
                    SceneManager::GetActiveScene()->AddGameObject(capsule);
                }
                if (ImGui::Button("Cilynder")) {
                    std::shared_ptr<Cilynder> cilynder = std::make_shared<Cilynder>();
                    cilynder->CreateCilynder(Config::shaderProgram);
                    cilynder->Start();
                    SceneManager::GetActiveScene()->AddGameObject(cilynder);
                }
                ImGui::EndMenu();
            }
            if (ImGui::Button("Sphere")) {
                std::shared_ptr<Sphere> sphere = std::make_shared<Sphere>();
                sphere->CreateSphere(Config::shaderProgram);
                sphere->Start();
                SceneManager::GetActiveScene()->AddGameObject(sphere);
            }
            if (ImGui::Button("Plane")) {
                std::shared_ptr<Plane> plane = std::make_shared<Plane>();
                plane->CreatePlane(Config::shaderProgram);
                plane->Start();
                SceneManager::GetActiveScene()->AddGameObject(plane);
            }
            if (ImGui::Button("Capsule")) {
                std::shared_ptr<Capsule> capsule = std::make_shared<Capsule>();
                capsule->CreateCapsule(Config::shaderProgram);
                capsule->Start();
                SceneManager::GetActiveScene()->AddGameObject(capsule);
            }
            if (ImGui::Button("Cilynder")) {
                std::shared_ptr<Cilynder> cilynder = std::make_shared<Cilynder>();
                cilynder->CreateCilynder(Config::shaderProgram);
                cilynder->Start();
                SceneManager::GetActiveScene()->AddGameObject(cilynder);
            }
            ImGui::EndMenu();
        }
        ImGui::EndPopup();
        }
        ImGui::PushItemFlag(ImGuiItemFlags_AllowDuplicateId, true);

        // Simple reordering
        int n = 0;
        //std::unordered_map<uint64_t, std::shared_ptr<GameObject>>::iterator it1 = gameObjects->begin();
        //for (auto& it1 : *gameObjects)
        //{
        //    const char* name = it1.second->GetName().data();
        //    ImGui::Selectable(name);

        //    if (ImGui::IsItemActive() && !ImGui::IsItemHovered())
        //    {
        //        int n_next = n + (ImGui::GetMouseDragDelta(0).y < 0.0f ? -1 : 1);
        //        if (n_next >= 0 && n_next < gameObjects->size())
        //        {
        //           //swap positions
        //            ImGui::ResetMouseDragDelta();
        //        }
        //    }
        //    n++;
        //}

        ImGui::PopItemFlag();
    ImGui::End();
}

// Auto-registration of the Hierarchy in the WindowRegistry
namespace
{
    bool registered = WindowRegistry::Register([]() -> std::unique_ptr<WindowsManager> { return std::make_unique<Hierarchy>(); });
}