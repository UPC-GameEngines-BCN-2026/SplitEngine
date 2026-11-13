#include "Hierarchy.h"
#include "WindowRegistry.h"

#include <algorithm>

#include "Config.h"
/*Engine should not include Editor classes*/ #include "Windows/GameWindow.h"
/*Engine should not include Editor classes*/ #include "Windows/SceneWindow.h"
/*Engine should not include Editor classes*/ #include "Windows/WindowsManagerSystem.h"
#include "Utility/SelectionManager.h"

#include <Geometry/ModelImporter.h>
#include <Scene/SceneManager.h>
#include "Input/DropHandler.h"
#include <GameObjects/2DObjects/Shape2D.h>
#include <GameObjects/3DObjects/Shape3D.h>
#include <Input/Input.h>
#include <Utility/MetaFiles/Meta.h>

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

    ImGui::Text(scene->GetName().c_str());

    if (hovered) {
        ImGui::SetWindowFocus();
        hovered = false;
    }

    position = ImGui::GetWindowPos();
    size = ImGui::GetWindowSize();

    // Deselect object if window is hovered and pressed left while ctrl is not holding or right mouse button without an object being pressed
    if (ImGui::IsWindowHovered() && ((Input::GetMouseButtonDown(SDL_BUTTON_LEFT) && !Input::GetKey(SDL_SCANCODE_LCTRL)) || Input::GetMouseButtonDown(SDL_BUTTON_RIGHT)) && !isItemHoveredAndSelected) {
        SelectionManager::Get().ClearSelection();
        scene->ClearSelected ();
    }
    if (Input::GetMouseButtonUp(SDL_BUTTON_LEFT)) isDragging = false;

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

        if (isSelecting && ImGui::Button("Delete")) {
            DeleteGameObject();
            ImGui::CloseCurrentPopup(); 
        }

        ImGui::EndPopup();
    }

    isItemHoveredAndSelected = false;

    ImGui::PushItemFlag(ImGuiItemFlags_AllowDuplicateId, true);

    auto& selection = SelectionManager::Get().GetSelection();
    if (IsInsideWindow(Input::GetMouseScreenPos()))
    {
        SetAssetDropTarget(selection);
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
    ShapeType object = ShapeType::Null;
    if (ImGui::Button("Cube"))      object = ShapeType::Cube;
    if (ImGui::Button("Sphere"))    object = ShapeType::Sphere;
    if (ImGui::Button("Capsule"))   object = ShapeType::Capsule;
    if (ImGui::Button("Cilynder"))  object = ShapeType::Cilynder;
    if (ImGui::Button("Cone"))      object = ShapeType::Cone;

    if (object != ShapeType::Null)
    {
        std::shared_ptr<Shape3D> shape3D = std::make_shared<Shape3D>();
        shape3D->CreateShape3D(object);
        shape3D->Start();
        scene->AddGameObject(shape3D);
        SelectionManager::Get().ClearSelection();
        scene->ClearSelected();
        SelectionManager::Get().Select(shape3D);
        shape3D->SetSelected(true);
        ImGui::CloseCurrentPopup();
    }
}

void Hierarchy::MoveObject(int pos, uint64_t id, std::shared_ptr<GameObject> gameObject) {
    std::shared_ptr<GameObject> go = scene->FindGameObjectById(id);
    if (gameObject!= nullptr && (go->HasChild(gameObject->GetId()) || go == gameObject)) return;
    if (go->GetParent() != nullptr) { //for objects that are children  
        if (gameObject == nullptr) {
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
        if (gameObject == nullptr) {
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


void Hierarchy::CreateObjectFromAsset(fs::path path)
{
    std::error_code ec;
    fs::path metaPath = "";
    if (FileSystem::HasValidMetaFile(path, ec)) metaPath = FileSystem::GetMetaPath(path, ec);
    else metaPath = FileSystem::AddMetaFile(path, ec);
    if (metaPath.empty()) return;

    Meta metaInfo = Json::Load<Meta>(metaPath.string().c_str());
    if (metaInfo.libPath.empty()) return;
    
    switch (metaInfo.type)
    {
    case MetaType::MODEL:
        Create3DModel(metaInfo.libPath);
        break;
    case MetaType::MATERIAL:
    case MetaType::GENERAL:
    default:
        break;
    }
    
}

void Hierarchy::Create3DModel(fs::path path)
{
    auto model = ModelImporter::Get().DeserializeModel(path.string());
    if (model && !model->meshes.empty())
    {
        std::string name = path.stem().string();

        auto& gameObject = std::make_shared<GameObject>();

        gameObject->SetName(name);
        gameObject->transform->position = { 0.0f, 0.0f, 0.0f };
        gameObject->transform->scale = { 1.0f, 1.0f, 1.0f };
        gameObject->AddComponent<MeshRenderer>();

        auto& renderer = gameObject->GetComponent<MeshRenderer>();
        renderer->meshes = model->meshes;

        for (int i = 0; i < model->meshes.size(); ++i)
            gameObject->AddComponent(renderer->meshes[i]);

        for (auto& m : model->materials)
            renderer->materials.push_back(std::make_shared<Material>(*m));

        for (int i = 0; i < renderer->materials.size(); ++i)
            gameObject->AddComponent(renderer->materials[i]);

        SceneManager::GetActiveScene()->AddGameObject(gameObject);

        SelectionManager::Get().Select(gameObject);
    }
}

void Hierarchy::SelectObjects() //iterates the parentobjects vector in selection manager
{
    gameObjects = SelectionManager::Get().parentObjects;
    uint64_t id;
    int n;
    for (n = 0; n < gameObjects.size(); n++)
    {
        //if (gameObjects[n].second->GetParent() != nullptr) continue;
        id = AddSeparator();
        if (id != -1) MoveObject(n,id, nullptr);

        ObjectSelection(gameObjects[n].first, gameObjects[n].second);
    }
    id = AddSeparator();
    if (id != -1) 
        MoveObject(n, id, nullptr);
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
    if (ImGui::IsItemClicked(0)|| ImGui::IsItemClicked(1)) {
        if (SelectionManager::Get().GetLockInspector()) return;
        gameObject->SetSelected(true);
        SelectionManager::Get().Select(scene->FindGameObjectById(id));
    }

    if (ImGui::IsItemHovered() && gameObject->GetSelected()) isItemHoveredAndSelected = true;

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
    SetAssetDropTarget({ gameObject });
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

void Hierarchy::SetAssetDropTarget(std::vector<std::shared_ptr<GameObject>> objects)
{
    if (ImGui::BeginDragDropTarget())
    {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ASSET_PATH"))
        {
            fs::path path = (char*)payload->Data;
            if (!objects.empty())
            {
                
                for (auto& s : objects)
                {
                    // if model add deserialize and add to object


                    // Hardcoded (temporal)
                    /*auto& renderer = s->GetComponent<MeshRenderer>();
                    auto& material = MaterialManager::Get().LoadMaterialFromPath((char*)payload->Data);
                    renderer->materials.push_back(material);*/

                    // Delete current material if there is one
                    auto* prevMaterial = s->TryGetComponent<Material>();
                    auto material = MaterialManager::Get().LoadMaterialFromPath(path);

                    if (!material) return;
                    if (prevMaterial && prevMaterial->GetId() == material->GetId()) return;

                    if (prevMaterial) s->DeleteComponent(prevMaterial->GetId());
                    if (auto& renderer = s->GetComponent<MeshRenderer>()) renderer->materials.push_back(material);

                    s->AddComponent<Material>(material);
                }
            }
            else {
                CreateObjectFromAsset(path);
            }
        }
        ImGui::EndDragDropTarget();
    }
}

// Auto-registration of the Hierarchy in the WindowRegistry
namespace
{
    bool registered = WindowRegistry::Register([]() -> std::unique_ptr<WindowsManager> { return std::make_unique<Hierarchy>(); });
}

