#include "Hierarchy.h"
#include "WindowRegistry.h"

#include <algorithm>

#include "Config.h"
#include "Editor/Windows/GameWindow.h"
#include "Editor/Windows/SceneWindow.h"
#include "Editor/Windows/WindowsManagerSystem.h"
#include "Engine/Utility/SelectionManager.h"

#include "Engine/GameObjects/3DObjects/Cube.h"
#include "Engine/GameObjects/3DObjects/Sphere.h"
#include "Engine/GameObjects/3DObjects/Cilynder.h"
#include "Engine/GameObjects/3DObjects/Capsule.h"
#include "Engine/GameObjects/3DObjects/Plane.h"
#include "Engine/GameObjects/3DObjects/Cone.h"
#include <Engine/Scene/SceneManager.h>
#include "Engine/Input/DropHandler.h"
#include <Engine/GameObjects/2DObjects/Shape2D.h>
#include <Engine/Input/Input.h>

Hierarchy::Hierarchy() 
{
    this->name = "Hierarchy";
    DropHandler::Get().AddDropHandler(name, [this](DropContext ctx) { /* load ctx.path and add game object */ });
    DropHandler::Get().AddHoverHandler(name, [this](DropContext ctx) { hovered = true; });
    base_flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick | ImGuiTreeNodeFlags_SpanAvailWidth;
}

void Hierarchy::SetScene(std::shared_ptr<Scene> scene)
{
    //this->scene = scene; se le está pasando ninguna referencia
}

void Hierarchy::DrawWindow() 
{
    if (!showWindow) return;
    if (scene == nullptr || scene != SceneManager::GetActiveScene()) scene = SceneManager::GetActiveScene(); //de momento
    if (sceneWindow != nullptr) sceneWindow = static_cast<SceneWindow*>(WindowsManagerSystem::Get()->GetWindowByName("Scene"));

    //*objectIDs = SceneManager::GetActiveScene()->objectIDs; //habría que pasarle la lista desde scene cada vez que se actualice

    if (!ImGui::Begin("Hierarchy")) 
    {
        ImGui::End();
        return;
    }

    if (hovered) {
        ImGui::SetWindowFocus();
        hovered = false;
    }

    position = ImGui::GetWindowPos();
    size = ImGui::GetWindowSize();

    if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGui::IsKeyDown(ImGuiKey::ImGuiKey_LeftCtrl)) {
        SelectionManager::Get().ClearSelection();
        scene->ClearSelected ();
    }
    if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) isDragging = false;

    if (ImGui::IsWindowHovered() && Input::GetMouseButtonDown(SDL_BUTTON_RIGHT)) ImGui::OpenPopup("my_toggle_popup");

    if (ImGui::BeginPopup("my_toggle_popup"))
    {
        bool isSelecting = !SelectionManager::Get().GetSelection().empty();
        if (ImGui::Button("Empty GameObject"))
        {
            std::shared_ptr<GameObject> emptyGameObject = std::make_shared<GameObject>();
            scene->AddGameObject(emptyGameObject);
            SelectionManager::Get().ClearSelection();
            ImGui::CloseCurrentPopup();
        }

        if (ImGui::BeginMenu("Create 2D Shape"))
        {
            Create2DShapeButtons();
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Create 3D Shape"))
        {
            Create3DShapeButtons();
            ImGui::EndMenu();
        }

        if (ImGui::Button("Delete") && isSelecting)
        {
            DeleteGameObject();
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }

    ImGui::PushItemFlag(ImGuiItemFlags_AllowDuplicateId, true);

    auto& selection = SelectionManager::Get().GetSelection();
    if (IsInsideWindow(Input::GetMouseScreenPos()))
    {
        if (ImGui::BeginDragDropTarget())
        {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ASSET_PATH"))
            {
                if (!selection.empty())
                {
                    for (auto& s : selection)
                    {
                        LOG((char*)payload->Data);
                    }
                }
            }
            ImGui::EndDragDropTarget();
        }
    }

    if (Input::GetKey(SDL_SCANCODE_DELETE)) DeleteGameObject();
       
    SelectObjects();

    ImGui::PopItemFlag();
    ImGui::End();
}

bool Hierarchy::IsInsideWindow(Vector2 pos)
{
    return pos.x >= position.x &&
        pos.x <= position.x + size.x &&
        pos.y >= position.y &&
        pos.y <= position.y + size.y;
}

void Hierarchy::Create2DShapeButtons()
{
    std::string object = "";
    if (ImGui::Button("Square"))    object = "Square";
    if (ImGui::Button("Triangle"))  object = "Triangle";
    if (ImGui::Button("Circle"))    object = "Circle";

    if (object != "")
    {
        std::shared_ptr<Shape2D> shape2D = std::make_shared<Shape2D>();
        shape2D->CreateShape2D(object);
        scene->AddGameObject(shape2D);

        SelectionManager::Get().ClearSelection();
        scene->ClearSelected();
        SelectionManager::Get().Select(shape2D);
        shape2D->SetSelected(true);

        ImGui::CloseCurrentPopup();
    }
}

void Hierarchy::Create3DShapeButtons()
{
    if (ImGui::Button("Cube")) { //generalizar creaci�n de formas (shape class con todos los "Create"?)
        std::shared_ptr<Cube> cube = std::make_shared<Cube>();
        cube->CreateCube(Config::shaderProgram);
        cube->Start();
        scene->AddGameObject(cube);
        SelectionManager::Get().ClearSelection();
        scene->ClearSelected();
        SelectionManager::Get().Select(cube);
        cube->SetSelected(true);
        ImGui::CloseCurrentPopup();
        //if (sceneWindow != NULL)sceneWindow->currentObject = scene->FindGameObjectById(scene->objectIDs[selected].first);
    }
    if (ImGui::Button("Sphere")) {
        std::shared_ptr<Sphere> sphere = std::make_shared<Sphere>();
        sphere->CreateSphere(Config::shaderProgram);
        sphere->Start();
        scene->AddGameObject(sphere);
        SelectionManager::Get().ClearSelection();
        scene->ClearSelected();
        SelectionManager::Get().Select(sphere);
        sphere->SetSelected(true);
        ImGui::CloseCurrentPopup();
    }
    if (ImGui::Button("Plane")) {
        std::shared_ptr<Plane> plane = std::make_shared<Plane>();
        plane->CreatePlane(Config::shaderProgram);
        plane->Start();
        scene->AddGameObject(plane);
        SelectionManager::Get().ClearSelection();
        scene->ClearSelected();
        SelectionManager::Get().Select(plane);
        plane->SetSelected(true);
        ImGui::CloseCurrentPopup();
    }
    if (ImGui::Button("Capsule")) {
        std::shared_ptr<Capsule> capsule = std::make_shared<Capsule>();
        capsule->CreateCapsule(Config::shaderProgram);
        capsule->Start();
        scene->AddGameObject(capsule);
        SelectionManager::Get().ClearSelection();
        scene->ClearSelected();
        SelectionManager::Get().Select(capsule);
        capsule->SetSelected(true);
        ImGui::CloseCurrentPopup();
    }
    if (ImGui::Button("Cilynder")) {
        std::shared_ptr<Cilynder> cilynder = std::make_shared<Cilynder>();
        cilynder->CreateCilynder(Config::shaderProgram);
        cilynder->Start();
        scene->AddGameObject(cilynder);
        SelectionManager::Get().ClearSelection();
        scene->ClearSelected();
        SelectionManager::Get().Select(cilynder);
        cilynder->SetSelected(true);
        ImGui::CloseCurrentPopup();
    }
    if (ImGui::Button("Cone")) {
        std::shared_ptr<Cone> cone = std::make_shared<Cone>();
        cone->CreateCone(Config::shaderProgram);
        cone->Start();
        scene->AddGameObject(cone);
        SelectionManager::Get().ClearSelection();
        scene->ClearSelected();
        SelectionManager::Get().Select(cone);
        cone->SetSelected(true);
        ImGui::CloseCurrentPopup();
    }
}

void Hierarchy::MoveObject(int pos, uint64_t id, std::shared_ptr<GameObject> gameObject) {
    std::shared_ptr<GameObject> go = scene->FindGameObjectById(id);
    if (gameObject!= NULL && (go->HasChild(gameObject->GetId()) || go == gameObject)) return;
    if (go->GetParent() != NULL) { //for objects that have parents  
        if (gameObject == NULL) {
            go->GetParent()->RemoveChild(id);
            SelectionManager::Get().parentObjects.insert(SelectionManager::Get().parentObjects.begin() + pos, std::make_pair(id, go));
        }
        else {
            int i = gameObject->GetChildPosition(id);
            if (go->GetParent() == gameObject && i < pos) {
                go->GetParent()->RemoveChild(id);
                gameObject->AddChildInPosition(go, pos-1);
            }
            else {
                go->GetParent()->RemoveChild(id);
                gameObject->AddChildInPosition(go, pos);
            }
        }
    }
    else {//for objects in the parentobjects vector in selection manager
        if (gameObject == NULL) {
            int i = SelectionManager::Get().GetPosition(id);
            if (i < pos) {
                SelectionManager::Get().DeleteGameObject(id);
                if (pos - 1 == SelectionManager::Get().parentObjects.size())SelectionManager::Get().parentObjects.push_back(std::make_pair(id, go)); 
                else SelectionManager::Get().parentObjects.insert(SelectionManager::Get().parentObjects.begin() + pos - 1, std::make_pair(id, go));
            }
            else {
                SelectionManager::Get().DeleteGameObject(id);
                SelectionManager::Get().parentObjects.insert(SelectionManager::Get().parentObjects.begin() + pos, std::make_pair(id, go));
            }
        }
        else {
            SelectionManager::Get().DeleteGameObject(id);
            gameObject->AddChildInPosition(go, pos);
        }
    }
}


void Hierarchy::SelectObjects() //iterates the parentobjects vector in selection manager
{
    gameObjects = SelectionManager::Get().parentObjects;
    uint64_t id;
    int n;
    for (n = 0; n < gameObjects.size(); n++)
    {
        //if (gameObjects[n].second->GetParent() != NULL) continue;
        id = AddSeparator();
        if (id != -1) MoveObject(n,id,NULL);

        ObjectSelection(gameObjects[n].first, gameObjects[n].second);
    }
    id = AddSeparator();
    if (id != -1) 
        MoveObject(n, id, NULL);
}


void Hierarchy::ObjectSelection(uint64_t id, std::shared_ptr<GameObject> gameObject) { //recursively draws each of the tree nodes
    ImGuiTreeNodeFlags node_flags = base_flags;
    static bool hasChildren = false;
    if (gameObject->GetChildren().size() == 0) {
        node_flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen; // ImGuiTreeNodeFlags_Bullet
        hasChildren = false;
    }
    else hasChildren = true;

    if (gameObject->GetSelected()) node_flags |= ImGuiTreeNodeFlags_Selected;
    std::string s = gameObject->GetName();

    bool is_open = ImGui::TreeNodeEx((void*)(intptr_t)id, node_flags, s.data(), id);
    if (ImGui::IsItemClicked()) {
        if (SelectionManager::Get().GetLockInspector()) return;
        gameObject->SetSelected(true);
        SelectionManager::Get().Select(scene->FindGameObjectById(id));
    }

    if (ImGui::BeginDragDropSource())
    {
        ImGui::SetDragDropPayload("MY_TREENODE_PAYLOAD_TYPE", &id, sizeof(uint64_t));
        ImGui::Text(gameObject->GetName().data());
        isDragging = true;
        ImGui::EndDragDropSource();
    }
    if (ImGui::BeginDragDropTarget())
    {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("MY_TREENODE_PAYLOAD_TYPE"))
        {
            IM_ASSERT(payload->DataSize == sizeof(uint64_t));
            uint64_t payload_n = *(const uint64_t*)payload->Data;
            std::shared_ptr<GameObject> go = scene->FindGameObjectById(payload_n);

            if (gameObject != go->GetParent() && !go->HasChild(gameObject->GetId())) {
                SelectionManager::Get().DeleteGameObject(payload_n);
                gameObject->AddChild(scene->FindGameObjectById(payload_n));
            }
        }
        ImGui::EndDragDropTarget();
    }
    if (is_open && hasChildren)
    {
        std::vector<std::pair<uint64_t, std::shared_ptr<GameObject>>> children = gameObject->GetChildren();
        int i;
        for (i = 0; i < children.size(); i++) {
            id = AddSeparator();
            if (id != -1) MoveObject(i, id, gameObject);   
            ObjectSelection(children[i].first, children[i].second);
       }
        id = AddSeparator();
        if (id != -1) MoveObject(i, id, gameObject);
        ImGui::TreePop();
    }
}


uint64_t Hierarchy::AddSeparator() { 
    uint64_t id = -1;
    //ImGui::SetNextItemAllowOverlap();
    ImGuiTreeNodeFlags node_flags = ImGuiTreeNodeFlags_FramePadding | ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen | ImGuiTreeNodeFlags_SpanAvailWidth;
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(-5.f, -5.f));

        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_HeaderActive, ImVec4(0, 0, 0, 0));
        ImGui::TreeNodeEx(" ", node_flags);
        ImGui::PopStyleColor();
        ImGui::PopStyleColor();
 
    if (ImGui::BeginDragDropTarget()) 
    {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("MY_TREENODE_PAYLOAD_TYPE"))
        {
            IM_ASSERT(payload->DataSize == sizeof(uint64_t));
            uint64_t payload_n = *(const uint64_t*)payload->Data;
            id = payload_n;
        }
        ImGui::EndDragDropTarget();
    }
    ImGui::PopStyleVar();
    if (isDragging) {
        ImGui::SameLine();
        ImGui::Separator();
    }
    return id;
}

void Hierarchy::DeleteGameObject()
{
    auto objectsToDelete = SelectionManager::Get().GetSelection();
    SelectionManager::Get().ClearSelection();

    for (auto& object : objectsToDelete)
        SceneManager::GetActiveScene()->DeleteSelectedObject(object->GetId());
}

// Auto-registration of the Hierarchy in the WindowRegistry
namespace
{
    bool registered = WindowRegistry::Register([]() -> std::unique_ptr<WindowsManager> { return std::make_unique<Hierarchy>(); });
}

