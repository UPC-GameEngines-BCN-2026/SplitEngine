#include "GizmoWindow.h"
#include "Input/Input.h"
#include "WindowRegistry.h"
#include "WindowsManagerSystem.h"
#include "SceneWindow.h"
#include  <SDL3/SDL_surface.h>
#include "ImGuizmo.h"
/*Engine should not include Editor classes*/ #include "Font/IconsFontAwesome6.h"

namespace Editor
{
    GizmoWindow::GizmoWindow()
    {
        this->name = "Gizmo";
    }

    void GizmoWindow::DrawWindow()
    {
        if (!showWindow) return;
        /*if (sceneWindow == nullptr)*/ sceneWindow = static_cast<SceneWindow*>(WindowsManagerSystem::Get()->GetWindowByName("Scene"));

        static ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoScrollbar |
            ImGuiWindowFlags_NoScrollWithMouse |
            ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_AlwaysAutoResize |
            ImGuiWindowFlags_NoDocking;
        if (ImGui::Begin("###transform", nullptr, flags))
        {
            ImGuiSelectableFlags selectableFlags = ImGuiSelectableFlags_None;

            const float size = ImGui::CalcTextSize(ICON_FA_O).x * 2;

            int i = 0;
            ImGui::PushID(i);

            ImGui::PushStyleColor(ImGuiCol_Header, (ImVec4)ImColor::HSV(0.02f, 0.6f, 0.6f));
            ImGui::PushStyleColor(ImGuiCol_HeaderHovered, (ImVec4)ImColor::HSV(0.02f, 0.8f, 0.8f));
            ImGui::PushStyleColor(ImGuiCol_HeaderActive, (ImVec4)ImColor::HSV(0.02f, 0.9, 0.9f));

            if (ImGui::Selectable(ICON_FA_PERSON, &isLocal, selectableFlags, ImVec2(size, size))) {
                SetMode(LOCAL);
            }
            ImGui::SameLine();
            if (ImGui::Selectable(ICON_FA_GLOBE, &isWorld, selectableFlags, ImVec2(size, size))) {
                SetMode(WORLD);
            }

            ImGui::PopStyleColor(3);
            ImGui::PopID();

            i++;
            ImGui::PushID(i);

            ImGui::Separator();

            //ImGui::PushStyleColor(ImGuiCol_Header, (ImVec4)ImColor::HSV(0.02f, 0.8f, 0.8f));

            if (!ImGui::GetIO().WantTextInput)
            {
                if (ImGui::Selectable(ICON_FA_ARROWS_LEFT_RIGHT, &isTranslate, selectableFlags, ImVec2(size, size)) || Input::GetKeyDown(SDL_SCANCODE_W))
                    SetOperation(TRANSLATE);

                if (ImGui::Selectable(ICON_FA_ARROW_ROTATE_RIGHT, &isRotate, selectableFlags, ImVec2(size, size)) || Input::GetKeyDown(SDL_SCANCODE_E))
                    SetOperation(ROTATE);

                if (ImGui::Selectable(ICON_FA_EXPAND, &isScale, selectableFlags, ImVec2(size, size)) || Input::GetKeyDown(SDL_SCANCODE_R))
                    SetOperation(SCALE);
            }
            ImGui::PopStyleColor(0);
            ImGui::PopID();
        }

        ImGui::End();
    }

    void GizmoWindow::SetOperation(OPERATION operation) {
        switch (operation)
        {
        case TRANSLATE:
            isTranslate = true;
            isRotate = false;
            isScale = false;
            sceneWindow->SetOperation(ImGuizmo::OPERATION::TRANSLATE);
            break;
        case ROTATE:
            isTranslate = false;
            isRotate = true;
            isScale = false;
            sceneWindow->SetOperation(ImGuizmo::OPERATION::ROTATE);
            break;
        case SCALE:
            isTranslate = false;
            isRotate = false;
            isScale = true;
            sceneWindow->SetOperation(ImGuizmo::OPERATION::SCALE);
            break;
        }
    }

    void GizmoWindow::SetMode(MODE mode) {
        switch (mode)
        {
        case LOCAL:
            isLocal = true;
            isWorld = false;
            sceneWindow->SetMode(ImGuizmo::MODE::LOCAL);
            break;
        case WORLD:
            isLocal = false;
            isWorld = true;
            sceneWindow->SetMode(ImGuizmo::MODE::WORLD);
            break;
        }
    }



    // Auto-registration of the ConfigurationWindow in the WindowRegistry
    namespace
    {
        bool registered = WindowRegistry::Register([]() -> std::unique_ptr<GizmoWindow> { return std::make_unique<GizmoWindow>(); });
    }
}