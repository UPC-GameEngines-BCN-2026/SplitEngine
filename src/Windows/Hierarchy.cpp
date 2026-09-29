#include "Hierarchy.h"
#include "WindowRegistry.h"

#include <algorithm>

Hierarchy::Hierarchy() 
{
    this->name = "Hierarchy";
}

void Hierarchy::DrawWindow() 
{
    if (!showWindow) return;
    if (!ImGui::Begin("Hierarchy")) 
    {
        ImGui::End();
        return;
    }
    ImGui::End();
}

// Auto-registration of the Hierarchy in the WindowRegistry
namespace
{
    bool registered = WindowRegistry::Register([]() -> std::unique_ptr<WindowsManager> { return std::make_unique<Hierarchy>(); });
}