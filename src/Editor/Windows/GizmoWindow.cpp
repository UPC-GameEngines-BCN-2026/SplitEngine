#include "GizmoWindow.h"
#include "WindowRegistry.h"
#include "WindowsManagerSystem.h"
#include "SceneWindow.h"
#include  <SDL3/SDL_surface.h>
#include "ImGuizmo.h"
/*Engine should not include Editor classes*/ #include "Font/IconsFontAwesome6.h"

GizmoWindow::GizmoWindow()
{
    this->name = "Gizmo";
}

void GizmoWindow::DrawWindow()
{
    if (!showWindow) return;
    if (sceneWindow != NULL) sceneWindow = static_cast<SceneWindow*>(WindowsManagerSystem::Get()->GetWindowByName("Scene"));

    static ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize;
    if (ImGui::Begin(" ", nullptr, flags))
    {
        ImGuiSelectableFlags selectableFlags = NULL;

        const float size = ImGui::CalcTextSize(ICON_FA_O).x * 2;

        int i = 0;
        ImGui::PushID(i);

        ImGui::PushStyleColor(ImGuiCol_Header, (ImVec4)ImColor::HSV(0.02f, 0.6f, 0.6f));
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, (ImVec4)ImColor::HSV(0.02f, 0.8f, 0.8f));
        ImGui::PushStyleColor(ImGuiCol_HeaderActive, (ImVec4)ImColor::HSV(0.02f, 0.9, 0.9f));        

        if (ImGui::Selectable(ICON_FA_PERSON, &isLocal, selectableFlags, ImVec2(size,size))) {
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

        if (ImGui::Selectable(ICON_FA_ARROWS_LEFT_RIGHT, &isTranslate, selectableFlags, ImVec2(size, size))) {
            SetOperation(TRANSLATE);
        }
            
        if (ImGui::Selectable(ICON_FA_ARROW_ROTATE_RIGHT, &isRotate, selectableFlags, ImVec2(size, size))) {
            SetOperation(ROTATE);
        }
        
        if (ImGui::Selectable(ICON_FA_EXPAND, &isScale, selectableFlags, ImVec2(size, size))) {
            SetOperation(SCALE);
        }
        ImGui::PopStyleColor(0);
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

void GizmoWindow::SetOperation(OPERATION operation) {
    switch (operation)
    {
    case TRANSLATE:
        isTranslate = true;
        isRotate = false;
        isScale = false;
        sceneWindow->gizmoType = ImGuizmo::OPERATION::TRANSLATE;
        break;
    case ROTATE:
        isTranslate = false;
        isRotate = true;
        isScale = false;
        sceneWindow->gizmoType = ImGuizmo::OPERATION::ROTATE;
        break;
    case SCALE:
        isTranslate = false;
        isRotate = false;
        isScale = true;
        sceneWindow->gizmoType = ImGuizmo::OPERATION::SCALE;
        break;
    }
}

void GizmoWindow::SetMode(MODE mode) {
    switch (mode)
    {
    case LOCAL:
        isLocal = true;
        isWorld = false;
        sceneWindow->mode = ImGuizmo::MODE::LOCAL;
        break;
    case WORLD:
        isLocal = false;
        isWorld = true;
        sceneWindow->mode = ImGuizmo::MODE::WORLD;
        break;
    }
}



// Auto-registration of the ConfigurationWindow in the WindowRegistry
namespace
{
    bool registered = WindowRegistry::Register([]() -> std::unique_ptr<GizmoWindow> { return std::make_unique<GizmoWindow>(); });
}