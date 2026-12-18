#include "Inspector.h"
#include "WindowRegistry.h"
#include "WindowsManagerSystem.h"
#include "Component/ComponentRegistry.h"
#include "Utility/SelectionManager.h"
#include "Utility/TagManager.h"
#include "Utility/LayerManager.h"
#include "Widgets/EditorCommands.h"
#include <Utility/FileSystem.h>
#include <Components/ScriptComponent.h>

#include <algorithm>
#include <memory>
#include <imgui.h>
#include <imgui_stdlib.h>

namespace Editor
{
    namespace
    {
        std::vector<std::string> FindScriptNames()
        {
            std::vector<std::string> names;
            std::error_code ec;
            fs::path assets = FileSystem::AssetsPath(ec);
            if (ec) return names;

            for (fs::recursive_directory_iterator it(assets, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec))
                if (it->is_regular_file(ec) && FileSystem::ToLower(it->path().extension().string()) == ".cs")
                    names.push_back(it->path().stem().string());

            std::sort(names.begin(), names.end());
            return names;
        }

        void AddScriptToObject(const std::string& className, const std::shared_ptr<GameObject>& object)
        {
            auto script = object->AddComponent<Engine::ScriptComponent>();
            if (script)
            {
                script->className = className;
                script->Start();
            }
        }
    }

    Inspector::Inspector()
    {
        this->name = "Inspector";
        lockLabel = SelectionManager::Get().GetLockInspector() ? ICON_FA_LOCK : ICON_FA_UNLOCK;
    }

    void Inspector::DrawWindow()
    {
        if (!showWindow) return;
        if (ImGui::Begin("Inspector"))
        {
            auto& selectionManager = SelectionManager::Get();
            const bool locked = selectionManager.GetLockInspector();
            if (selectionManager.GetSelectionType() == SelectionType::Asset && !locked)
            {
                DrawAsset(selectionManager.GetAssetSelection());
                ImGui::End();
                return;
            }

            if (selectionManager.GetSelectionType() == SelectionType::Resource && !locked)
            {
                DrawResource(selectionManager.GetResourceSelection());
                ImGui::End();
                return;
            }

            std::vector<std::shared_ptr<Engine::GameObject>> selection = selectionManager.GetSelection();

            if (selection.empty() && !objectSelected) {
                ImGui::Text("No object selected");
                ImGui::End();
                return;
            }

            std::shared_ptr<Engine::GameObject> object;
            if (objectSelected) object = objectSelected;
            else object = selection.front();

            ImGui::BeginChild(
                "ObjectFrame",
                ImVec2(0, 0),
                ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY
            );

            DrawActiveAndName(object);

            ImGui::SameLine(ImGui::GetContentRegionAvail().x - 20);

            if (ImGui::Button(lockLabel, { 20,20 }))
            {
                selectionManager.ToogleLockInspector();
                if (locked)
                {
                    lockLabel = ICON_FA_LOCK;
                    objectSelected = selection[0];
                }
                else
                {
                    lockLabel = ICON_FA_UNLOCK;
                    objectSelected = nullptr;
                }
            }

            ImGui::Separator();

            DrawGameObject(object);

            ImGui::EndChild();
            SetAssetDropTarget(object);

            ImGui::End();

            return;

            ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_DefaultOpen;

            for (auto& object : selection)
            {
                if (object != selection[0]) continue; // Temporal because multiselection inspector is not done

                if (!object) continue;

                if (flags == 0)
                {
                    ImGui::Separator();
                    ImGui::Spacing();
                }

                ImGui::PushID(object.get());

                ImGui::BeginChild(
                    "ObjectFrame",
                    ImVec2(0, 0),
                    ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY
                );

                bool treeNodeOpen = ImGui::TreeNodeEx("##GameObjectHeader",
                    flags
                    | ImGuiTreeNodeFlags_Framed
                    | ImGuiTreeNodeFlags_SpanAvailWidth
                    | ImGuiTreeNodeFlags_AllowItemOverlap
                );

                ImGui::SameLine();
                DrawActiveAndName(object);

                if (treeNodeOpen)
                {
                    DrawGameObject(object);
                    ImGui::TreePop();
                }

                ImGui::EndChild();
                SetAssetDropTarget(object);

                ImGui::Spacing();

                ImGui::PopID();

                flags = ImGuiTreeNodeFlags_None;
            }
        }

        ImGui::End();
    }

    void Inspector::DrawAsset(std::shared_ptr<Engine::IAsset> asset)
    {
        if (!asset) return;

        ImGui::Text(asset->GetPath().filename().string().c_str());
        ImGui::Separator();

        asset->DrawInspector();

        //if (ImGui::Button("Apply")) asset->Save();
    }

    void Inspector::DrawResource(Engine::Meta* resource)
    {
        if (!resource) return;

        ImGui::Text(fs::path(resource->m_assetPath).stem().string().c_str());
        ImGui::Separator();

        resource->DrawInspector();
    }

    void Inspector::DrawGameObject(std::shared_ptr<Engine::GameObject> object)
    {
        const auto& tagMap = Engine::TagManager::Get().GetTags();

        std::vector<const char*> tags;
        tags.reserve(tagMap.size());

        for (const auto& [id, name] : tagMap) tags.push_back(name.c_str());

        const json before = ModifyGameObjectCommand::Snapshot(*object);
        if (ImGui::Combo("Tag", &object->tag, tags.data(), (int)tags.size())) CommitObjectEdit(object, before);

        ImGui::SameLine();
        if (ImGui::Button(ICON_FA_GEAR "##Tags")) Editor::WindowsManagerSystem::Get()->GetWindowByName("Tags")->showWindow = true;

        //ImGui::SameLine();

        const auto& layerMap = Engine::LayerManager::Get().GetLayers();

        std::vector<const char*> layers;
        layers.reserve(layerMap.size());

        for (const auto& [id, name] : layerMap) layers.push_back(name.c_str());

        if (ImGui::Combo("Layer", &object->layer, layers.data(), (int)layers.size())) CommitObjectEdit(object, before);

        ImGui::SameLine();
        if (ImGui::Button(ICON_FA_GEAR "##Layers")) Editor::WindowsManagerSystem::Get()->GetWindowByName("Layers")->showWindow = true;

        bool isStatic = object->GetBodyType() == Engine::BodyType::STATIC;
        if (ImGui::Checkbox("Static", &isStatic)) object->SetStatic(isStatic);

        ImGui::SeparatorText("Components");

        DrawComponent(object->transform, false);
        for (auto& component : object->GetComponents()) DrawComponent(component.second, component.second->CanBeDisabled());

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (ImGui::Button("Add component...")) ImGui::OpenPopup("component_popup");
        SetAssetDropTarget(object);
        if (ImGui::BeginPopup("component_popup"))
        {
            static ImGuiTextFilter filter;
            static std::vector<std::string> scriptNames;
            if (ImGui::IsWindowAppearing())
            {
                ImGui::SetKeyboardFocusHere();
                filter.Clear();
                scriptNames = FindScriptNames();
            }
            ImGui::SetNextItemShortcut(ImGuiMod_Ctrl | ImGuiKey_F);
            filter.Draw("##Filter", -FLT_MIN);

            for (const auto& [name, component] : Engine::ComponentRegistry::Get().GetEntries())
            {
                if (name == "Script") continue;
                if (filter.PassFilter(name.c_str()))
                    if (ImGui::MenuItem(name.c_str()))
                        component(object);
            }

            bool separatorDrawn = false;
            for (const auto& scriptName : scriptNames)
            {
                if (!filter.PassFilter(scriptName.c_str())) continue;

                if (!separatorDrawn)
                {
                    ImGui::SeparatorText("Scripts");
                    separatorDrawn = true;
                }

                if (ImGui::MenuItem((std::string(ICON_FA_FILE_CODE " ") + scriptName).c_str()))
                    AddScriptToObject(scriptName, object);
            }

            ImGui::EndPopup();
        }
    }

    void Inspector::DrawComponent(std::shared_ptr<Component> component, bool canBeDisabled)
    {
        ImGui::PushID(component.get());

        ImGui::BeginChild(
            "ComponentFrame",
            ImVec2(0, 0),
            ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY
        );

        bool compOpen = ImGui::TreeNodeEx("##ComponentHeader",
            ImGuiTreeNodeFlags_DefaultOpen
            | ImGuiTreeNodeFlags_Framed
            | ImGuiTreeNodeFlags_SpanAvailWidth
            | ImGuiTreeNodeFlags_AllowItemOverlap
        );

        if (ImGui::BeginPopupContextItem("righclick_popup"))
        {
            ImGui::BeginDisabled(!component->CanBeRemoved());
            if (ImGui::MenuItem("Delete"))
            {
                component->GetGameObject()->DeleteComponent(component->GetId());
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndDisabled();
            ImGui::EndPopup();
        }

        ImGui::SameLine();
        if (canBeDisabled)
            if (ImGui::Checkbox("##Active", &component->active))
                PushComponentActiveEdit(component);

        ImGui::SameLine();
        if (component->GetType() == Engine::GetTypeId<Engine::ScriptComponent>())
        {
            const std::string& className = static_cast<Engine::ScriptComponent*>(component.get())->className;
            ImGui::Text("%s (Script)", className.empty() ? "Script" : className.c_str());
        }
        else ImGui::Text(Engine::ComponentRegistry::Get().GetName(component.get()).c_str());

        if (compOpen) {
            ImGui::BeginGroup();
            component->DrawInspectorFields();
            ImGui::EndGroup();
            TrackComponentEdit(component);
            ImGui::TreePop();
        }

        ImGui::EndChild();

        ImGui::PopID();
    }

    void Inspector::SetAssetDropTarget(std::shared_ptr<Engine::GameObject> object)
    {
        if (ImGui::BeginDragDropTarget())
        {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ASSET_PATH"))
            {
                fs::path path = (char*)payload->Data;

                if (FileSystem::ToLower(path.extension().string()) == ".cs")
                    AddScriptToObject(path.stem().string(), object);
                else
                    SelectionManager::Get().AddAssetToObject(path, object);
            }
            ImGui::EndDragDropTarget();
        }
    }

    void Inspector::DrawActiveAndName(const std::shared_ptr<Engine::GameObject>& object)
    {
        const json before = ModifyGameObjectCommand::Snapshot(*object);

        if (ImGui::Checkbox("##Active", &object->active)) CommitObjectEdit(object, before);

        ImGui::SameLine();
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 25);
        ImGui::InputText("##Name", &object->name);

        if (ImGui::IsItemActivated())
        {
            objectEditStart = before;
            objectEditId = object->GetId();
        }
        if (ImGui::IsItemDeactivatedAfterEdit() && objectEditId == object->GetId())
            CommitObjectEdit(object, objectEditStart);
    }

    void Inspector::CommitObjectEdit(const std::shared_ptr<Engine::GameObject>& object, json before)
    {
        json after = ModifyGameObjectCommand::Snapshot(*object);
        if (before == after) return;

        UndoManager::Get().Push(std::make_unique<ModifyGameObjectCommand>(object->GetId(), std::move(before), std::move(after)));
    }

    void Inspector::PushComponentActiveEdit(std::shared_ptr<Component> component)
    {
        json after = ModifyComponentCommand::Snapshot(*component);
        json before = after;
        before["active"] = !component->active;

        UndoManager::Get().Push(std::make_unique<ModifyComponentCommand>(component->GetGameObject()->GetId(), ModifyComponentCommand::Key(*component), std::move(before), std::move(after)));
    }

    void Inspector::TrackComponentEdit(std::shared_ptr<Component> component)
    {
        const uint64_t id = Editor::ModifyComponentCommand::Key(*component);

        if (ImGui::IsItemDeactivatedAfterEdit())
        {
            auto it = componentEditStart.find(id);
            if (it != componentEditStart.end())
            {
                json after = ModifyComponentCommand::Snapshot(*component);
                auto go = component->GetGameObject();
                if (it->second != after && go)
                    UndoManager::Get().Push(std::make_unique<ModifyComponentCommand>(go->GetId(), id, std::move(it->second), std::move(after)));
                if (!go) Engine::LOG_ERROR("No GameObject found for component with ID: ", id);
                componentEditStart.erase(it);
            }
        }

        if (ImGui::IsItemActivated())
            componentEditStart[id] = ModifyComponentCommand::Snapshot(*component);
    }

    // Auto-registration of the Hierarchy in the WindowRegistry
    namespace
    {
        bool registered = Editor::WindowRegistry::Register([]() -> std::unique_ptr<Editor::WindowsManager> { return std::make_unique<Editor::Inspector>(); });
    }
}