#pragma once

#include <algorithm>
#include <functional>
#include <system_error>
#include <string>
#include <unordered_set>
#include <vector>

#include <imgui.h>

#include "Utility/SelectorAction.h"
#include "Utility/FileSystem.h"
#include "GameObject/GameObject.h"
#include "Scene/SceneManager.h"
#include "Component/ComponentRegistry.h"

namespace Editor
{
	using namespace Engine;

    template <class T>
    struct SelectableObject {
        std::shared_ptr<T> object;
        uint64_t id;
        std::string name;
    };

    template <class T>
    class ObjectSelector
    {
    public:
        using ObjectAction = std::function<void(std::shared_ptr<T>)>;

        void Show(const char* name, ObjectAction selectAction, ObjectAction deselectAction, uint64_t current = -1);

    private:

        bool ObjectSelectorList(const std::vector<SelectableObject<T>>& objects, const char* filter);

        std::vector<int> GetVisibleObjects(const std::vector<SelectableObject<T>>& objects, const char* filter);

        std::vector<SelectableObject<T>> GetObjects();

        bool showingScene = false;
        bool popupPositionSet = false;
        char fileFilter[128] = {};
        char sceneFilter[128] = {};
        SelectableObject<T>* selected = nullptr;
        SelectableObject<T>* currentObject = nullptr;
        ImVec2 popupPosition = {};
        std::vector<SelectableObject<T>> objectsFromScene;
    };

    template<class T>
    inline std::vector<SelectableObject<T>> ObjectSelector<T>::GetObjects()
    {
        static_assert(std::is_base_of_v<Component, T>, "ObjectSelector<T>: T must be GameObject or derive from Component");

        std::vector<SelectableObject<T>> objects;

        auto scene = SceneManager::GetActiveScene();
        for (auto& [id, go] : scene->GetAllGameObjects())
        {
            for (auto& [compid, comp] : go->GetComponents<T>())
            {
                if (std::shared_ptr<Component> typed = std::static_pointer_cast<Component>(comp))
                {
                    SelectableObject<T> item;
                    item.object = comp;
                    item.id = compid;
                    item.name = go->GetName() + " (" + ComponentRegistry::Get().GetName(typed.get()) + ")";
                    objects.push_back(std::move(item));
                }
            }
        }

        return objects;
    }

    template<>
    inline std::vector<SelectableObject<GameObject>> ObjectSelector<GameObject>::GetObjects()
    {
        std::vector<SelectableObject<GameObject>> objects;

        auto scene = SceneManager::GetActiveScene();
        for (auto& [id, go] : scene->GetAllGameObjects())
        {
            SelectableObject<GameObject> item;
            item.object = go;
            item.id = go->GetId();
            item.name = go->GetName();
            objects.push_back(std::move(item));
        }

        return objects;
    }

    template<class T>
    inline void ObjectSelector<T>::Show(const char* name, ObjectAction selectAction, ObjectAction deselectAction, uint64_t current)
    {
        SelectorAction action = NO_ACTION;

        ImGui::PushID(name);

        bool hasCurrentAsset = current != -1;
        if (hasCurrentAsset && !currentObject) {
            objectsFromScene = GetObjects();
            for (SelectableObject<T> obj : objectsFromScene) if (obj.id == current) currentObject = new SelectableObject<T>(obj);
        }
        else if (!hasCurrentAsset) currentObject = nullptr;
        hasCurrentAsset = currentObject;

        if (!hasCurrentAsset) ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        ImGui::TextUnformatted(name);
        if (!hasCurrentAsset) ImGui::PopStyleColor();
        ImGui::SameLine();
        const std::string selectedText = hasCurrentAsset ? currentObject->name : "Select object...";
        if (ImGui::Button(selectedText.c_str()))
        {
            popupPosition = ImGui::GetItemRectMin();
            popupPosition.y = ImGui::GetItemRectMax().y + 4.0f;
            popupPositionSet = true;

            if (currentObject) selected = currentObject;
            else selected = nullptr;

            objectsFromScene = GetObjects();

            fileFilter[0] = '\0';
            sceneFilter[0] = '\0';
            showingScene = false;

            ImGui::OpenPopup("##AssetSelector");
        }
        /*
        if (ImGui::BeginDragDropTarget())
        {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ASSET_PATH"))
            {
                fs::path path = (char*)payload->Data;
                if (extensions.count(path.extension())) selectAction(path);
                else {
                    std::error_code ec;
                    if (FileSystem::HasValidMetaFile(path, ec)) {
                        fs::path metaPath = FileSystem::GetMetaPath(path, ec);
                        fs::path libPath = Json::Load<Meta>(metaPath.string().c_str()).libPath;
                        if (extensions.count(libPath.extension())) selectAction(libPath);
                    }
                }
            }
            ImGui::EndDragDropTarget();
        }
        */
        if (popupPositionSet)
        {
            ImGui::SetNextWindowPos(popupPosition, ImGuiCond_Appearing);
            popupPositionSet = false;
        }

        if (ImGui::BeginPopup("##AssetSelector", ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::TextUnformatted("Select an asset");
            ImGui::SameLine();

            if (ImGui::BeginTabBar("##AssetsTabs"))
            {
                if (ImGui::BeginTabItem("Scene"))
                {
                    showingScene = true;

                    ImGui::SetNextItemWidth(420.0f);
                    ImGui::InputTextWithHint("##SceneFilter", "Search scene assets...", sceneFilter, sizeof(sceneFilter));

                    if (ObjectSelectorList(objectsFromScene, sceneFilter)) action = ASSET_SELECTED;

                    ImGui::EndTabItem();
                }

                ImGui::EndTabBar();
            }

            ImGui::Separator();

            ImGui::Text("Selected: %s", selected ? selected->name.c_str() : "(none)");

            ImGui::BeginDisabled(!selected);

            if (ImGui::Button("Select"))
            {
                action = ASSET_SELECTED;
                ImGui::CloseCurrentPopup();
            }

            ImGui::EndDisabled();

            ImGui::SameLine();

            ImGui::BeginDisabled(!hasCurrentAsset);

            if (ImGui::Button("Deselect"))
            {
                action = ASSET_DESELECTED;
                ImGui::CloseCurrentPopup();
            }

            ImGui::EndDisabled();

            ImGui::SameLine();

            if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup();

            ImGui::EndPopup();
        }

        ImGui::PopID();

        switch (action)
        {
        case ASSET_SELECTED:
            if (selected) {
                selectAction(selected->object);
                selected = nullptr;
            }
            break;
        case ASSET_DESELECTED:
            if (hasCurrentAsset) {
                deselectAction(currentObject->object);
                selected = nullptr;
            }
            break;
        case NO_ACTION:
        default:
            break;
        }
    }

    template<class T>
    inline std::vector<int> ObjectSelector<T>::GetVisibleObjects(const std::vector<SelectableObject<T>>& objects, const char* filter)
    {
        std::vector<int> result;
        const std::string query = FileSystem::ToLower(std::string(filter));
        result.reserve(objects.size());

        for (int i = 0; i < static_cast<int>(objects.size()); ++i)
        {
            const SelectableObject<T>& object = objects[i];
            const std::string name = FileSystem::ToLower(object.name);

            if (query.empty() || name.find(query) != std::string::npos)
                result.push_back(i);
        }

        return result;
    }

    template<class T>
    inline bool ObjectSelector<T>::ObjectSelectorList(const std::vector<SelectableObject<T>>& objects, const char* filter)
    {
        bool confirmed = false;

        const std::vector<int> visible = GetVisibleObjects(objects, filter);

        ImGuiTableFlags flags =
            ImGuiTableFlags_RowBg |
            ImGuiTableFlags_ScrollY |
            ImGuiTableFlags_SizingStretchProp |
            ImGuiTableFlags_BordersInnerV;

        if (ImGui::BeginTable("##AssetList", 1, flags, ImVec2(520.0f, 320.0f)))
        {
            ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 1.0f);

            ImGuiListClipper clipper;
            clipper.Begin(static_cast<int>(visible.size()));

            while (clipper.Step())
            {
                for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row)
                {
                    const SelectableObject<T>& object = objects[visible[row]];

                    ImGui::PushID(visible[row]);

                    ImGui::TableNextRow();
                    ImGui::TableNextColumn();

                    const bool isSelected = selected && object.id == selected->id;
                    const bool clicked = ImGui::Selectable(object.name.c_str(), isSelected, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick);

                    if (clicked)
                    {
                        selected = new SelectableObject<T>(object);
                        if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                        {
                            confirmed = true;
                            ImGui::CloseCurrentPopup();
                        }
                    }

                    ImGui::PopID();
                }
            }

            ImGui::EndTable();
        }

        return confirmed;
    }
}