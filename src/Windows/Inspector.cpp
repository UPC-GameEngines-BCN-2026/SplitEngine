#include "Inspector.h"
#include "WindowRegistry.h"
#include "Component/ComponentRegistry.h"
#include "Utility/SelectionManager.h"
#include <memory>
#include <imgui.h>
#include <imgui_stdlib.h>

Inspector::Inspector()
{
    this->name = "Inspector";
}

void Inspector::DrawWindow()
{
    if (!showWindow) return;
    if (ImGui::Begin("Inspector"))
    {
        auto& selection = SelectionManager::Get().GetSelection();
        
        if (selection.empty()) {
            ImGui::Text("No object selected");
            ImGui::End();
            return;
        }

        if (selection.size() == 1) {
			DrawGameObject(selection[0]);
            ImGui::End();
			return;
        }

        ImGuiTreeNodeFlags open = ImGuiTreeNodeFlags_DefaultOpen;
        for (auto& object : selection)
        {
            if (!object) continue;

            if (open == 0)
            {
                ImGui::Separator();
                ImGui::Spacing();
            }

            ImGui::PushID(object.get());

            ImGui::BeginChild(
                "GameObjectFrame",
                ImVec2(0, 0),
                ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY
            );

            std::string label = object->name + "###GameObject";
            if (ImGui::TreeNodeEx(label.c_str(), open | ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_SpanAvailWidth))
            {
                DrawGameObject(object);
                ImGui::TreePop();
            }

            ImGui::EndChild();

            ImGui::Spacing();

            ImGui::PopID();

            open = 0;
        }
    }

    ImGui::End();
}

void Inspector::DrawGameObject(std::shared_ptr<GameObject> object)
{
    ImGui::InputText("Name", &object->name);
    ImGui::SameLine();
    ImGui::Checkbox("Active", &object->active);

    int selectedTag = object->tag;
    char* tags[] = {"TAG 1", "TAG 2", "TAG 3", "TAG 4", "TAG 5"}; // TODO: when tag manager is implemented, add available options
    if (ImGui::Combo("Tag", &selectedTag, tags, (int)(sizeof(tags) / sizeof(*(tags))))) object->tag = selectedTag;

    //ImGui::SameLine();
    
    int selectedLayer = object->layer;
    char* layers[] = { "LAYER 1", "LAYER 2", "LAYER 3", "LAYER 4", "LAYER 5" }; // TODO: when layer manager is implemented, add available options
    if (ImGui::Combo("Layer", &selectedLayer, layers, (int)(sizeof(layers) / sizeof(*(layers))))) object->layer = selectedLayer;

    ImGui::SeparatorText("Components");

    DrawComponent(object->transform, false);
    for (auto& component : object->GetComponents()) DrawComponent(component.second.get());

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (ImGui::Button("Add component...")) ImGui::OpenPopup("component_popup");
    if (ImGui::BeginPopup("component_popup"))
    {
        static ImGuiTextFilter filter;
        if (ImGui::IsWindowAppearing())
        {
            ImGui::SetKeyboardFocusHere();
            filter.Clear();
        }
        ImGui::SetNextItemShortcut(ImGuiMod_Ctrl | ImGuiKey_F);
        filter.Draw("##Filter", -FLT_MIN);

        for (const auto& [name, addFn] : ComponentRegistry::Get().GetEntries())
            if (filter.PassFilter(name.c_str()))
                if (ImGui::MenuItem(name.c_str()))
                    addFn(object);

        ImGui::EndPopup();
    }
}

void Inspector::DrawComponent(Component* component, bool canBeDisabled)
{
    ImGui::PushID(component);

    ImGui::BeginChild(
        "ComponentFrame",
        ImVec2(0, 0),
        ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY
    );

    if (ImGui::TreeNodeEx(ComponentRegistry::Get().GetName(component).c_str(), ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_SpanAvailWidth)) {
        if (canBeDisabled)
        {
            ImGui::Checkbox("Active", &component->active);
            ImGui::Separator();
        }
        component->DrawInspectorFields();
		ImGui::TreePop();
    }

    ImGui::EndChild();

    ImGui::PopID();
}

// Auto-registration of the Hierarchy in the WindowRegistry
namespace
{
    bool registered = WindowRegistry::Register([]() -> std::unique_ptr<WindowsManager> { return std::make_unique<Inspector>(); });
}