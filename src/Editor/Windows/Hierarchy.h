#pragma once

#include <iostream>
#include <vector>
#include "imgui.h"
#include "PrintLog/LogEntry.h"
#include "WindowsManager.h"
/*Engine should not include Editor classes*/ #include "Windows/SceneWindow.h"
#include "Utility/SelectionManager.h"
#include "Scene/Scene.h"

// He creado la ventana de la jerarqu�a porque me daba tock que no estuviera xd
class Hierarchy : public WindowsManager 
{
public:
    Hierarchy();

    void SetScene(std::shared_ptr<Scene> scene);

    void DrawWindow() override;

    bool IsInsideWindow(Vector2 pos) override;

private:
    void Create2DShapeButtons();
    void Create3DShapeButtons();
    void SelectNewGameObject(const std::shared_ptr<GameObject>& go);

    std::shared_ptr<GameObject> CreateGameObject(std::string name = "");
    void AddAssetToObject(fs::path path, std::shared_ptr<GameObject> object = nullptr);
    void Add3DModel(fs::path path, std::shared_ptr<GameObject> object = nullptr);
    void AddMaterial(fs::path path, std::shared_ptr<GameObject> object = nullptr);
    void SelectObjects();
    void MoveObject(int pos, uint64_t id, std::shared_ptr<GameObject> gameObject);
    void ObjectSelection(uint64_t id, std::shared_ptr<GameObject> gameObject);
    uint64_t AddSeparator() const;
    void DeleteGameObjects();
    void SetAssetDropTarget(std::vector<std::shared_ptr<GameObject>> objects);
    void GetGameObjectsSons(const std::shared_ptr<GameObject>& go, std::vector<std::shared_ptr<GameObject>>& out);

private:
    SDL_Window* window = nullptr;
    std::shared_ptr<Scene> scene;
    SceneWindow* sceneWindow;
    uint64_t selectedID;
    int item_highlighted_idx = -1; // Here we store our highlighted data as an index.
    int currentSelected;

    bool hovered = false;
    bool isDragging = false;
    bool clearSelection = true;
    bool isItemHoveredAndSelected = false;
    ImGuiTreeNodeFlags base_flags;
    std::vector<std::pair<uint64_t, std::shared_ptr<GameObject>>> gameObjects;
    std::vector<std::shared_ptr<GameObject>> gameObjectsToDelete;

    ImVec2 position;
    ImVec2 size;

    //std::unordered_map<uint64_t, std::shared_ptr<GameObject>>* gameObjects; //reference to map of game objects of the current scene
    //std::vector<std::pair<uint64_t, std::string>>* objectIDs; //reference to vector with pairs of id and name of game objects of the current scene
};