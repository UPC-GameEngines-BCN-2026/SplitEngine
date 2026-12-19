#pragma once
#include <imgui.h>

namespace Editor
{
    inline bool ClickedOnEmptySpace(float minY = -FLT_MAX)
    {
        if (!ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows)) return false;
        if (ImGui::IsAnyItemHovered()) return false;
        if (Input::GetKey(SDL_SCANCODE_LCTRL) || Input::GetKey(SDL_SCANCODE_LSHIFT)) return false;
        if (ImGui::GetMousePos().y < minY) return false;

        return ImGui::IsMouseClicked(ImGuiMouseButton_Left);
    }
}