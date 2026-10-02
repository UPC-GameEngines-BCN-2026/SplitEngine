#include "Inspector.h"
#include "WindowRegistry.h"
#include <memory>
#include <imgui.h>

Inspector::Inspector()
{
    this->name = "Inspector";
}

void Inspector::DrawWindow()
{
    if (!showWindow) return;
    if (ImGui::Begin("Inspector"))
    {
        // Get the selected GameObject and shows its information

    }

    ImGui::End();
}

// Auto-registration of the Hierarchy in the WindowRegistry
namespace
{
    bool registered = WindowRegistry::Register([]() -> std::unique_ptr<WindowsManager> { return std::make_unique<Inspector>(); });
}