#include "GizmoWindow.h"
#include "WindowRegistry.h"
#include "WindowsManagerSystem.h"
#include "SceneWindow.h"
#include  <SDL3/SDL_surface.h>
#include "ImGuizmo.h"

extern WindowsManagerSystem* windowsManager;

GizmoWindow::GizmoWindow()
{
    this->name = "Gizmo";
}

void GizmoWindow::DrawWindow()
{
    if (!showWindow) return;
    if (sceneWindow != NULL) sceneWindow = static_cast<SceneWindow*>(windowsManager->GetWindowByName("Scene"));
    if (ImGui::Begin(" "))
    {
        int i = 0;
        ImGui::PushID(i);
        ImGui::PushStyleColor(ImGuiCol_Button, (ImVec4)ImColor::HSV(0.02f, 0.6f, 0.6f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, (ImVec4)ImColor::HSV(0.02f, 0.7f, 0.7f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, (ImVec4)ImColor::HSV(0.02f, 0.8f, 0.8f));
        if (ImGui::Button("LOCAL")) {
            if (sceneWindow != NULL)sceneWindow->mode = ImGuizmo::MODE::LOCAL;
        }
        ImGui::SameLine();
        if (ImGui::Button("WORLD")) {
            if (sceneWindow != NULL)sceneWindow->mode = ImGuizmo::MODE::WORLD;
        }
        ImGui::PopStyleColor(3);
        ImGui::PopID();

        i++;
        ImGui::PushID(i);
        ImGui::PushStyleColor(ImGuiCol_Button, (ImVec4)ImColor::HSV(0.6f, 0.6f, 0.6f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, (ImVec4)ImColor::HSV(0.6f, 0.7f, 0.7f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, (ImVec4)ImColor::HSV(0.6f, 0.8f, 0.8f));

        if (ImGui::Button("Translate")) {
            if (sceneWindow != NULL)sceneWindow->gizmoType = ImGuizmo::OPERATION::TRANSLATE;
        }
            
        if (ImGui::Button("Rotate")) {
            if (sceneWindow != NULL)sceneWindow->gizmoType = ImGuizmo::OPERATION::ROTATE;
        }
        
        if (ImGui::Button("Scale")) {
            if (sceneWindow != NULL)sceneWindow->gizmoType = ImGuizmo::OPERATION::SCALE;
        }
        ImGui::PopStyleColor(3);
        ImGui::PopID();
         
        //for (int i = 0; i < 3; i++)
        //{
            //// UV coordinates are often (0.0f, 0.0f) and (1.0f, 1.0f) to display an entire textures.
            //// Here are trying to display only a 32x32 pixels area of the texture, hence the UV computation.
            //// Read about UV coordinates here: https://github.com/ocornut/imgui/wiki/Image-Loading-and-Displaying-Examples
            //const char* iconPath = "Assets/EngineIcon.bmp";
            //SDL_Surface* iconSurface = SDL_LoadBMP(iconPath);
            //int my_tex_w = iconSurface->w; // Regular user code should never have to care about TexData-> fields, but since we want to display the entire texture here, we pull Width/Height from it.
            //int my_tex_h = iconSurface->h;

            //ImGui::PushID(i);
            //if (i > 0)
            //    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(i - 1.0f, i - 1.0f));
            //ImVec2 size = ImVec2(64.0f, 64.0f);                         // Size of the image we want to make visible
            //ImVec2 uv0 = ImVec2(0.0f, 0.0f);                            // UV coordinates for lower-left
            //ImVec2 uv1 = ImVec2(64.0f / my_tex_w, 64.0f / my_tex_h);     // UV coordinates for (32,32) in our texture
            //ImVec4 bg_col = ImVec4(0.0f, 0.0f, 0.0f, 1.0f);             // Black background
            //ImVec4 tint_col = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);           // No tint
            //ImGui::ImageButton("", (ImTextureID)(intptr_t)iconSurface, ImVec2(my_tex_w, my_tex_h),uv0,uv1,bg_col,tint_col);
            //ImGui::PopID();
            //ImGui::SameLine();
        //}
        //ImGui::TreePop();
    }

    ImGui::End();
}

// Auto-registration of the ConfigurationWindow in the WindowRegistry
namespace
{
    bool registered = WindowRegistry::Register([]() -> std::unique_ptr<GizmoWindow> { return std::make_unique<GizmoWindow>(); });
}