#include "Hierarchy.h"
#include "WindowRegistry.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <type_traits>
#include <unordered_set>

#include "Config.h"
#include "Utility/SelectionManager.h"

#include "Input/DropHandler.h"
#include <Primitives/2DObjects/Shape2D.h>
#include <Primitives/3DObjects/Shape3D.h>
#include <Input/Input.h>
#include <Components/MaterialComponent.h>
#include <Utility/MetaFiles/Meta.h>
#include "FileManagerWindow.h"

namespace Editor
{
    namespace
    {
        bool MatchesFilter(const std::string& name, const std::string& lowerFilter)
        {
            return FileSystem::ToLower(name).find(lowerFilter) != std::string::npos;
        }

        constexpr ImGuiDragDropFlags kDropFlags = ImGuiDragDropFlags_AcceptBeforeDelivery | ImGuiDragDropFlags_AcceptNoDrawDefaultRect;

        int RootIndexOf(uint64_t id)
        {
            auto& roots = SelectionManager::Get().parentObjects;
            for (int i = 0; i < (int)roots.size(); i++)
                if (roots[i].first == id) return i;

            return -1;
        }

        void RemoveFromRootList(uint64_t id)
        {
            auto& roots = SelectionManager::Get().parentObjects;
            roots.erase(std::remove_if(roots.begin(), roots.end(), [id](const auto& entry) { return entry.first == id; }), roots.end());
        }

        void InsertInRootList(int pos, uint64_t id, const std::shared_ptr<GameObject>& go)
        {
            auto& roots = SelectionManager::Get().parentObjects;
            pos = std::clamp(pos, 0, (int)roots.size());
            roots.insert(roots.begin() + pos, std::make_pair(id, go));
        }

        int SyncRootList(const std::vector<std::pair<uint64_t, std::shared_ptr<GameObject>>>& all)
        {
            auto& roots = SelectionManager::Get().parentObjects;

            std::unordered_set<uint64_t> validRoots;
            for (const auto& entry : all)
                if (entry.second && !entry.second->GetParent())
                    validRoots.insert(entry.second->GetId());

            std::remove_reference_t<decltype(roots)> ordered;
            std::unordered_set<uint64_t> seen;

            for (const auto& entry : roots)
            {
                if (!entry.second) continue;
                const uint64_t id = entry.first;
                if (!validRoots.count(id)) continue;
                if (!seen.insert(id).second) continue;
                ordered.push_back(entry);
            }

            for (const auto& entry : all)
            {
                if (!entry.second) continue;
                const uint64_t id = entry.second->GetId();
                if (!validRoots.count(id)) continue;
                if (!seen.insert(id).second) continue;
                ordered.push_back(std::make_pair(id, entry.second));
            }

            roots = std::move(ordered);
            return (int)roots.size();
        }
    }

    Hierarchy::Hierarchy()
    {
        this->name = "Hierarchy";
        DropHandler::Get().AddDropHandler(name, [this](DropContext ctx) {});
        DropHandler::Get().AddHoverHandler(name, [this](DropContext ctx) { hovered = true; });
        base_flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick | ImGuiTreeNodeFlags_SpanAvailWidth;
    }

    void Hierarchy::SetScene(std::shared_ptr<Scene> scene)
    {
    }

    void Hierarchy::DrawWindow()
    {
        if (!showWindow) return;
        if (scene == nullptr || scene != SceneManager::GetActiveScene()) scene = SceneManager::GetActiveScene();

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

        DetectSelectionChange();

        DrawToolbar();
        ImGui::Separator();

        const float treeStartY = ImGui::GetCursorScreenPos().y;
        const bool mouseBelowToolbar = ImGui::GetMousePos().y >= treeStartY;
        const bool modifierHeld = Input::GetKey(SDL_SCANCODE_LCTRL) || Input::GetKey(SDL_SCANCODE_LSHIFT);
        const bool inspectorLocked = SelectionManager::Get().GetLockInspector();

        // Improve this if
        if (!inspectorLocked && mouseBelowToolbar && ImGui::IsWindowHovered()
            && ((Input::GetMouseButtonDown(SDL_BUTTON_LEFT) && !modifierHeld && !ImGui::IsAnyItemHovered())
                || Input::GetMouseButtonDown(SDL_BUTTON_RIGHT)) && !isItemHoveredAndSelected
            && ImGui::IsAnyItemHovered() && Input::GetMouseButtonUp(SDL_BUTTON_LEFT))
        {
            SelectionManager::Get().ClearSelection();
            scene->ClearSelected();
        }

        isItemHoveredAndSelected = false;
        nodeDropTargeted = false;
        visibleOrder.clear();
        rowIndex = 0;
        hasPendingRange = false;

        gameObjects.assign(scene->GetGameObjects().begin(), scene->GetGameObjects().end());
        rootCount = SyncRootList(gameObjects);

        HandleShortcuts();

        ImGui::PushItemFlag(ImGuiItemFlags_AllowDuplicateId, true);
        PushTreeStyle();

        if (searchBuffer[0] != '\0') DrawFilteredList();
        else
        {
            const std::string sceneName = scene->GetName() + "###HierarchySceneRoot";

            if (revealSelection) ImGui::SetNextItemOpen(true, ImGuiCond_Always);

            const bool sceneOpen = ImGui::TreeNodeEx(
                sceneName.c_str(),
                ImGuiTreeNodeFlags_DefaultOpen |
                ImGuiTreeNodeFlags_OpenOnArrow |
                ImGuiTreeNodeFlags_SpanAvailWidth
            );

            AcceptRootDrop(rootCount, 1);

            if (sceneOpen)
            {
                SelectObjects();
                ImGui::TreePop();
            }

            const ImVec2 avail = ImGui::GetContentRegionAvail();
            ImGui::Dummy(ImVec2(avail.x, std::max(avail.y, 24.0f)));

            AcceptRootDrop(rootCount, 2);
            revealSelection = false;
        }

        PopTreeStyle();
        ImGui::PopItemFlag();

        ResolveRange();

        if (renaming)
        {
            bool found = false;
            for (auto& go : visibleOrder)
                if (go->GetId() == renameId)
                {
                    found = true; break;
                }
            if (!found) renaming = false;
        }

        if (ImGui::BeginPopupContextWindow("##HierarchyWindowContext", ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems))
        {
            DrawCreateMenu(false);
            ImGui::EndPopup();
        }

        DeleteGameObjects();

        SetWindowAssetDropTarget();

        ImGui::End();
    }

    bool Hierarchy::IsInsideWindow(Vector2 pos)
    {
        return pos.x >= position.x &&
            pos.x <= position.x + size.x &&
            pos.y >= position.y &&
            pos.y <= position.y + size.y;
    }

    void Hierarchy::DetectSelectionChange()
    {
        const auto& selection = SelectionManager::Get().GetSelection();

        std::vector<uint64_t> ids;
        ids.reserve(selection.size());
        for (const auto& go : selection)
            if (go) ids.push_back(go->GetId());

        if (ids == lastSelectionIds) return;

        lastSelectionIds = ids;
        revealScrolled = false;

        if (ids.empty()) return;

        revealSelection = true;
        revealTargetId = ids.back();
    }

    bool Hierarchy::HasSelectedDescendant(const std::shared_ptr<GameObject>& go) const
    {
        for (const auto& selected : SelectionManager::Get().GetSelection())
        {
            if (!selected || selected == go) continue;
            if (selected->IsDescendantOf(go)) return true;
        }

        return false;
    }

    void Hierarchy::DrawToolbar()
    {
        if (ImGui::Button("+")) ImGui::OpenPopup("##HierarchyCreatePopup");

        if (ImGui::BeginPopup("##HierarchyCreatePopup"))
        {
            DrawCreateMenu(false);
            ImGui::EndPopup();
        }

        ImGui::SameLine();
        ImGui::SetNextItemWidth(-1.f);
        ImGui::InputTextWithHint("##HierarchySearch", "Search...", searchBuffer, sizeof(searchBuffer));
    }

    void Hierarchy::DrawFilteredList()
    {
        const std::string filter = FileSystem::ToLower(searchBuffer);

        for (auto& entry : gameObjects)
        {
            if (!MatchesFilter(entry.second->GetName(), filter)) continue;
            ObjectSelection(entry.second, nullptr, 0, true);
        }
    }

    void Hierarchy::PushTreeStyle()
    {
        ImGui::PushStyleVar(ImGuiStyleVar_IndentSpacing, 14.f);
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(ImGui::GetStyle().ItemSpacing.x, 2.f));
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, 2.f));
        ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.17f, 0.36f, 0.53f, 1.f));
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(0.22f, 0.42f, 0.60f, 0.55f));
        ImGui::PushStyleColor(ImGuiCol_HeaderActive, ImVec4(0.17f, 0.36f, 0.53f, 1.f));
    }

    void Hierarchy::PopTreeStyle()
    {
        ImGui::PopStyleColor(3);
        ImGui::PopStyleVar(3);
    }

    void Hierarchy::DrawRowBackground(ImVec2 rectMin, ImVec2 rectMax)
    {
        const float halfSpacing = ImGui::GetStyle().ItemSpacing.y * 0.5f;
        const float x0 = ImGui::GetWindowPos().x;
        const float x1 = x0 + ImGui::GetWindowWidth();

        if (rowIndex % 2 == 1)
        {
            const float y0 = std::round(rectMin.y - halfSpacing);
            const float y1 = std::round(rectMax.y + halfSpacing);
            ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(x0, y0), ImVec2(x1, y1), ImGui::GetColorU32(ImGuiCol_TableRowBgAlt));
        }

        rowIndex++;
    }

    void Hierarchy::DrawDropIndicator(int zone, ImVec2 rectMin, ImVec2 rectMax)
    {
        ImDrawList* drawList = ImGui::GetWindowDrawList();
        const ImU32 color = IM_COL32(90, 160, 255, 255);

        if (zone == 1)
        {
            drawList->AddRect(rectMin, rectMax, color, 0.f, 0, 1.5f);
            return;
        }

        const float y = zone == 0 ? rectMin.y : rectMax.y;
        drawList->AddLine(ImVec2(rectMin.x, y), ImVec2(rectMax.x, y), color, 2.f);
    }

    bool Hierarchy::CanDrop(const std::shared_ptr<GameObject>& dragged, const std::shared_ptr<GameObject>& destParent)
    {
        if (!destParent) return true;
        if (destParent->GetId() == dragged->GetId()) return false;
        return !destParent->IsDescendantOf(dragged);
    }

    void Hierarchy::DrawCreateMenu(bool asChild)
    {
        auto& selection = SelectionManager::Get().GetSelection();
        std::shared_ptr<GameObject> parent = nullptr;
        if (asChild && selection.size() == 1) parent = selection[0];

        if (ImGui::MenuItem("Create Empty"))
            SelectNewGameObject(GameObject::Initialize("GameObject", parent));

        if (ImGui::BeginMenu("2D Object"))
        {
            Create2DShapeButtons(parent);
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("3D Object"))
        {
            Create3DShapeButtons(parent);
            ImGui::EndMenu();
        }
    }

    void Hierarchy::DrawItemContextMenu()
    {
        auto& selection = SelectionManager::Get().GetSelection();

        if (ImGui::MenuItem("Rename", "F2", false, selection.size() == 1)) StartRename(selection[0]);
        if (ImGui::MenuItem("Delete", "Del", false, !selection.empty())) gameObjectsToDelete = selection;

        ImGui::Separator();
        DrawCreateMenu(true);
    }

    void Hierarchy::AcceptRootDrop(int pos, int zone)
    {
        if (!ImGui::BeginDragDropTarget()) return;

        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("MY_TREENODE_PAYLOAD_TYPE", kDropFlags))
        {
            const ImVec2 rectMin = ImGui::GetItemRectMin();
            const ImVec2 rectMax = ImGui::GetItemRectMax();

            DrawDropIndicator(zone, rectMin, rectMax);

            if (payload->IsDelivery())
            {
                const uint64_t draggedId = *(const uint64_t*)payload->Data;
                if (scene->FindGameObjectById(draggedId)) MoveObject(pos, draggedId, nullptr);
            }
        }

        ImGui::EndDragDropTarget();
    }

    void Hierarchy::Create2DShapeButtons(const std::shared_ptr<GameObject>& parent)
    {
        if (ImGui::MenuItem("Square"))   SelectNewGameObject(Shape2D::Create("Square", parent));
        if (ImGui::MenuItem("Triangle")) SelectNewGameObject(Shape2D::Create("Triangle", parent));
        if (ImGui::MenuItem("Circle"))   SelectNewGameObject(Shape2D::Create("Circle", parent));
    }

    void Hierarchy::Create3DShapeButtons(const std::shared_ptr<GameObject>& parent)
    {
        if (ImGui::MenuItem("Cube"))     SelectNewGameObject(Shape3D::Create(ShapeType::Cube, parent));
        if (ImGui::MenuItem("Sphere"))   SelectNewGameObject(Shape3D::Create(ShapeType::Sphere, parent));
        if (ImGui::MenuItem("Capsule"))  SelectNewGameObject(Shape3D::Create(ShapeType::Capsule, parent));
        if (ImGui::MenuItem("Cilynder")) SelectNewGameObject(Shape3D::Create(ShapeType::Cilynder, parent));
        if (ImGui::MenuItem("Cone"))     SelectNewGameObject(Shape3D::Create(ShapeType::Cone, parent));
    }

    void Hierarchy::SelectNewGameObject(const std::shared_ptr<GameObject>& go)
    {
        if (!go) return;

        ApplySelection({ go });
        anchorId = go->GetId();
    }

    void Hierarchy::ApplySelection(const std::vector<std::shared_ptr<GameObject>>& list)
    {
        if (SelectionManager::Get().GetLockInspector()) return;

        SelectionManager::Get().ClearSelection();
        scene->ClearSelected();

        for (auto& go : list)
        {
            if (!go) continue;
            SelectionManager::Get().Select(go);
        }
    }

    void Hierarchy::HandleItemClick(const std::shared_ptr<GameObject>& go, bool rightClick)
    {
        const uint64_t goId = go->GetId();
        const bool ctrl = Input::GetKey(SDL_SCANCODE_LCTRL);
        const bool shift = Input::GetKey(SDL_SCANCODE_LSHIFT);
        const bool alreadySelected = go->GetSelected();

        if (rightClick)
        {
            if (!alreadySelected) ApplySelection({ go });
            anchorId = goId;
            return;
        }

        if (shift && anchorId != (uint64_t)-1)
        {
            pendingRangeId = goId;
            hasPendingRange = true;
            return;
        }

        if (ctrl)
        {
            std::vector<std::shared_ptr<GameObject>> current = SelectionManager::Get().GetSelection();

            if (alreadySelected) current.erase(std::remove(current.begin(), current.end(), go), current.end());
            else current.push_back(go);

            ApplySelection(current);
            anchorId = goId;
            return;
        }

        ApplySelection({ go });
        anchorId = goId;
    }

    void Hierarchy::ResolveRange()
    {
        if (!hasPendingRange) return;
        hasPendingRange = false;

        int a = -1;
        int b = -1;
        for (int i = 0; i < (int)visibleOrder.size(); i++)
        {
            const uint64_t id = visibleOrder[i]->GetId();
            if (id == anchorId) a = i;
            if (id == pendingRangeId) b = i;
        }

        if (b < 0) return;
        if (a < 0) a = b;
        if (a > b) std::swap(a, b);

        std::vector<std::shared_ptr<GameObject>> range(visibleOrder.begin() + a, visibleOrder.begin() + b + 1);
        ApplySelection(range);
    }

    void Hierarchy::HandleShortcuts()
    {
        if (renaming) return;
        if (ImGui::GetIO().WantTextInput) return;

        auto& selection = SelectionManager::Get().GetSelection();
        if (selection.empty()) return;

        if (Input::GetKey(SDL_SCANCODE_DELETE)) gameObjectsToDelete = selection;
        if (Input::GetKey(SDL_SCANCODE_F2) && selection.size() == 1) StartRename(selection[0]);
    }

    void Hierarchy::StartRename(const std::shared_ptr<GameObject>& go)
    {
        if (!go) return;

        renaming = true;
        renameFocus = true;
        renameId = go->GetId();
        std::snprintf(renameBuffer, sizeof(renameBuffer), "%s", go->GetName().c_str());
    }

    void Hierarchy::CommitRename(const std::shared_ptr<GameObject>& go)
    {
        if (renameBuffer[0] != '\0') go->SetName(renameBuffer);
        renaming = false;
    }

    void Hierarchy::DrawRenameInput(const std::shared_ptr<GameObject>& go, ImVec2 rowMin)
    {
        ImGui::SetCursorScreenPos(ImVec2(rowMin.x + ImGui::GetTreeNodeToLabelSpacing(), rowMin.y));

        if (renameFocus)
        {
            ImGui::SetKeyboardFocusHere();
            renameFocus = false;
        }

        ImGui::SetNextItemWidth(-1.f);
        const bool entered = ImGui::InputText("##HierarchyRename", renameBuffer, sizeof(renameBuffer), ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);
        const bool deactivated = ImGui::IsItemDeactivated();

        if (Input::GetKey(SDL_SCANCODE_DELETE)) renaming = false;
        else if (entered || deactivated) CommitRename(go);
    }

    void Hierarchy::MoveObject(int pos, uint64_t id, std::shared_ptr<GameObject> gameObject)
    {
        std::shared_ptr<GameObject> go = scene->FindGameObjectById(id);
        if (!go) return;

        scene->MarkOctreeDirty();
        if (gameObject == nullptr)
        {
            const int oldRootIndex = RootIndexOf(id);

            if (auto oldParent = go->GetParent()) oldParent->RemoveChild(id);

            if (oldRootIndex >= 0)
            {
                RemoveFromRootList(id);
                if (oldRootIndex < pos) --pos;
            }

            InsertInRootList(pos, id, go);
            return;
        }

        if (go == gameObject || gameObject->IsDescendantOf(go)) return;

        RemoveFromRootList(id);
        gameObject->AddChildInPosition(go, pos);
    }

    void Hierarchy::SelectObjects()
    {
        const auto roots = SelectionManager::Get().parentObjects;

        int n = 0;
        for (const auto& entry : roots)
        {
            if (!entry.second) continue;
            ObjectSelection(entry.second, nullptr, n);
            n++;
        }
        rootCount = n;
    }

    void Hierarchy::ObjectSelection(std::shared_ptr<GameObject> gameObject, std::shared_ptr<GameObject> parent, int index, bool flat)
    {
        const uint64_t goId = gameObject->GetId();
        visibleOrder.push_back(gameObject);

        ImGuiTreeNodeFlags node_flags = base_flags;
        const bool hasChildren = !flat && gameObject->GetChildren().size() != 0;

        if (!hasChildren) node_flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
        if (gameObject->GetSelected()) node_flags |= ImGuiTreeNodeFlags_Selected;

        const bool isRenaming = renaming && renameId == goId;
        const std::string label = isRenaming ? std::string("##renaming") : gameObject->GetName();

        if (revealSelection && hasChildren && HasSelectedDescendant(gameObject))
            ImGui::SetNextItemOpen(true, ImGuiCond_Always);

        // Draws the background in a separate channel to avoid overlapping with the tree node's own background.
        ImDrawList* drawList = ImGui::GetWindowDrawList();
        ImDrawListSplitter splitter;
        splitter.Split(drawList, 2);
        splitter.SetCurrentChannel(drawList, 1);

        bool is_open = ImGui::TreeNodeEx((void*)(intptr_t)goId, node_flags, "%s", label.c_str());

        const ImGuiID nodeId = ImGui::GetItemID();
        const ImVec2 rowMin = ImGui::GetItemRectMin();
        const ImVec2 rowMax = ImGui::GetItemRectMax();

        if (revealSelection && !revealScrolled && goId == revealTargetId)
        {
            if (!ImGui::IsItemVisible()) ImGui::SetScrollHereY(0.5f);
            revealScrolled = true;
        }

        splitter.SetCurrentChannel(drawList, 0);
        DrawRowBackground(rowMin, rowMax);
        splitter.Merge(drawList);

        if ((ImGui::IsItemClicked(0) || ImGui::IsItemClicked(1)) && !ImGui::IsItemToggledOpen())
            HandleItemClick(gameObject, ImGui::IsItemClicked(1));

        if (ImGui::IsItemHovered() && gameObject->GetSelected()) isItemHoveredAndSelected = true;

        if (ImGui::BeginPopupContextItem())
        {
            DrawItemContextMenu();
            ImGui::EndPopup();
        }

        if (!isRenaming && ImGui::BeginDragDropSource())
        {
            uint64_t payloadId = goId;
            ImGui::SetDragDropPayload("MY_TREENODE_PAYLOAD_TYPE", &payloadId, sizeof(uint64_t));
            ImGui::Text("%s", gameObject->GetName().c_str());
            ImGui::EndDragDropSource();
        }

        if (!flat && !isRenaming) HandleNodeDrop(gameObject, parent, index, is_open, hasChildren, nodeId);

        if (isRenaming) DrawRenameInput(gameObject, rowMin);

        if (is_open && hasChildren)
        {
            auto children = gameObject->GetChildren();
            for (int i = 0; i < (int)children.size(); i++)
                ObjectSelection(children[i].second, gameObject, i);
            ImGui::TreePop();
        }
    }

    void Hierarchy::HandleNodeDrop(const std::shared_ptr<GameObject>& target, const std::shared_ptr<GameObject>& parent, int index, bool isOpen, bool hasChildren, ImGuiID nodeId)
    {
        if (!ImGui::BeginDragDropTarget()) return;
        nodeDropTargeted = true;

        const ImVec2 rmin = ImGui::GetItemRectMin();
        const ImVec2 rmax = ImGui::GetItemRectMax();
        const float h = std::max(rmax.y - rmin.y, 1.f);
        const float ratio = (ImGui::GetMousePos().y - rmin.y) / h;

        int zone = 1;
        if (ratio < 0.25f) zone = 0;
        else if (ratio > 0.75f) zone = 2;

        std::shared_ptr<GameObject> destParent = target;
        int destIndex = (int)target->GetChildren().size();

        if (zone == 0)
        {
            destParent = parent;
            destIndex = index;
        }
        else if (zone == 2)
        {
            if (isOpen && hasChildren)
            {
                destParent = target;
                destIndex = 0;
            }
            else
            {
                destParent = parent;
                destIndex = index + 1;
            }
        }

        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("MY_TREENODE_PAYLOAD_TYPE", kDropFlags))
        {
            DrawDropIndicator(zone, rmin, rmax);

            if (payload->IsDelivery())
            {
                const uint64_t draggedId = *(const uint64_t*)payload->Data;
                std::shared_ptr<GameObject> dragged = scene->FindGameObjectById(draggedId);

                if (dragged && dragged != target && CanDrop(dragged, destParent))
                {
                    MoveObject(destIndex, draggedId, destParent);
                    if (destParent == target) ImGui::GetStateStorage()->SetInt(nodeId, 1);
                }
            }
        }

        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ASSET_PATH", kDropFlags))
        {
            DrawDropIndicator(zone, rmin, rmax);

            if (payload->IsDelivery())
            {
                fs::path path = (char*)payload->Data;

                if (zone == 1) SelectionManager::Get().AddAssetToObject(path, target);
                else
                {
                    auto created = SelectionManager::Get().AddAssetToObject(path);
                    if (created) MoveObject(destIndex, created->GetId(), destParent);
                }
            }
        }

        ImGui::EndDragDropTarget();
    }

    void Hierarchy::DeleteGameObjects()
    {
        if (gameObjectsToDelete.empty()) return;

        SelectionManager::Get().ClearSelection();
        for (auto& object : gameObjectsToDelete) GameObject::Delete(object);
        gameObjectsToDelete.clear();
    }

    void Hierarchy::SetWindowAssetDropTarget() const
    {
        if (nodeDropTargeted) return;

        ImGuiWindow* window = ImGui::GetCurrentWindow();
        ImGuiID id = ImGui::GetID("##HierarchyWindowDropTarget");

        if (ImGui::BeginDragDropTargetCustom(window->InnerRect, id))
        {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ASSET_PATH"))
            {
                fs::path path = (char*)payload->Data;
                SelectionManager::Get().AddAssetToObject(path);
            }
            ImGui::EndDragDropTarget();
        }
    }

    namespace
    {
        bool registered = WindowRegistry::Register([]() -> std::unique_ptr<WindowsManager> { return std::make_unique<Hierarchy>(); });
    }
}