#pragma once

#include <iostream>
#include <vector>
#include <string>
#include <memory>
#include <cstdint>
#include <utility>
#include "imgui.h"
#include <imgui_internal.h>
#include "WindowsManager.h"
#include "Utility/SelectionManager.h"
#include "Scene/Scene.h"

namespace Editor
{
    using namespace Engine;

    class Hierarchy : public WindowsManager
    {
    public:
        Hierarchy();

        void DrawWindow() override;

        bool IsInsideWindow(Vector2 pos) override;

    private:
        bool RefreshScene();
        void UpdateWindowState();
        void BeginTreeFrame();
        void DrawTree();
        void DrawSceneRoot();
        void ValidateRenaming();
        void DrawWindowContextMenu();
        void HandleEmptyClick(float treeStartY);

        void DrawToolbar();
        void DrawFilteredList();
        void DrawCreateMenu(bool asChild);
        void DrawItemContextMenu();
        void Create2DShapeButtons(const std::shared_ptr<GameObject>& parent);
        void Create3DShapeButtons(const std::shared_ptr<GameObject>& parent);
        void SelectNewGameObject(const std::shared_ptr<GameObject>& go);

        void PushTreeStyle();
        void PopTreeStyle();
        void DrawRowBackground(ImVec2 rectMin, ImVec2 rectMax);

        void SelectObjects();
        void ObjectSelection(std::shared_ptr<GameObject> gameObject, std::shared_ptr<GameObject> parent, int index, bool flat = false);

        void AcceptRootDrop(int pos, int zone);
        void HandleNodeDrop(const std::shared_ptr<GameObject>& target, const std::shared_ptr<GameObject>& parent, int index, bool isOpen, bool hasChildren, ImGuiID nodeId);
        void DrawDropIndicator(int zone, ImVec2 rectMin, ImVec2 rectMax);
        bool CanDrop(const std::shared_ptr<GameObject>& dragged, const std::shared_ptr<GameObject>& destParent);
        void MoveObject(int pos, uint64_t id, std::shared_ptr<GameObject> gameObject);
        void SetWindowAssetDropTarget() const;

        void HandleItemClick(const std::shared_ptr<GameObject>& go, bool rightClick);
        void ApplySelection(const std::vector<std::shared_ptr<GameObject>>& list);

        // To select multiple objects with shift
        void ResolveRange();
        void HandleShortcuts();
        void DetectSelectionChange();
        bool HasSelectedDescendant(const std::shared_ptr<GameObject>& go) const;

        void StartRename(const std::shared_ptr<GameObject>& go);
        void DrawRenameInput(const std::shared_ptr<GameObject>& go, ImVec2 rowMin);

        void CommitRename(const std::shared_ptr<GameObject>& go);
        void DeleteGameObjects();

    private:
        std::shared_ptr<Scene> scene;

        bool hovered = false;
        bool nodeDropTargeted = false;
        ImGuiTreeNodeFlags base_flags = 0;
        std::vector<std::pair<uint64_t, std::shared_ptr<GameObject>>> gameObjects;
        std::vector<std::shared_ptr<GameObject>> gameObjectsToDelete;
        std::vector<std::shared_ptr<GameObject>> visibleOrder;

        char searchBuffer[128] = {};

        bool renaming = false;
        bool renameFocus = false;
        uint64_t renameId = 0;
        char renameBuffer[128] = {};

        uint64_t anchorId = (uint64_t)-1;
        uint64_t pendingRangeId = 0;
        bool hasPendingRange = false;

        std::vector<uint64_t> lastSelectionIds;
        bool revealSelection = false;
        bool revealScrolled = false;
        uint64_t revealTargetId = 0;

        int rowIndex = 0;
        int rootCount = 0;

        ImVec2 position;
        ImVec2 size;
    };
}