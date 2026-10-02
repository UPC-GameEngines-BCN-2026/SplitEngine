#include "Inspector.h"
#include "WindowRegistry.h"
#include <memory>
#include <imgui.h>

Inspector::Inspector()
{
    this->name = "Inspector";
}

void Inspector::SetObject(std::shared_ptr<GameObject> object)
{
    this->object = object;
}

void Inspector::DrawWindow()
{
    if (!showWindow) return;
    if (ImGui::Begin("Inspector") && object)
    {
        ImGui::Text("Name", object->name.c_str());
        ImGui::SameLine();
        ImGui::Checkbox("Active", &object->active);

        ImGui::Separator();

        DrawComponent(object->transform, false);
        for (auto& component : object->GetComponents()) DrawComponent(component.second.get());
        
        ImGui::Separator();

        if (ImGui::Button("Add Component"))
        {
            ImGui::OpenPopup("AddComponentPopup");
		}
		if (ImGui::BeginPopupModal("AddComponentPopup", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
		{
			ImGui::Text("Select a component type:");
			ImGui::Separator();
		}
    }

    ImGui::End();
}

void Inspector::DrawComponent(Component* component, bool canBeDisabled)
{
    if (ImGui::TreeNodeEx(component->GetComponentTypeName().c_str(), ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_SpanAvailWidth)) {
        if (canBeDisabled)
        {
            ImGui::Checkbox("Active", &component->active);
            ImGui::Separator();
        }
        component->DrawInspectorFields();
		ImGui::TreePop();
    }
}

// Auto-registration of the Hierarchy in the WindowRegistry
namespace
{
    bool registered = WindowRegistry::Register([]() -> std::unique_ptr<WindowsManager> { return std::make_unique<Inspector>(); });
}