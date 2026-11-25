#include "EditorModule.h"
#include "Engine.h"

#include <PrintLog/Log.h>

// ImGui
#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_opengl3.h"
#include "imgui_internal.h"

#include "ImGuizmo.h"

/*Engine should not include Editor classes*/ #include <../Editor/Font/FontLoader.h>
/*Engine should not include Editor classes*/ #include <../Editor/Widgets/UndoManager.h>
#include <implot.h>

bool EditorModule::Init()
{
    auto& windowModule = Engine::Get().windowModule;
    if (!windowModule)
    {
        LOG_ERROR("No window module founded");
        return false;
    }

    // IMGUI
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    LOG("ImGui context created successfully.");

    ImPlot::CreateContext();
    LOG("ImPlot context created successfully.");

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;         // Enable Docking

    // Setup Platform/Renderer backends
    ImGui_ImplSDL3_InitForOpenGL(windowModule->GetWindow(), windowModule->GetContext());
    LOG("ImGui backend for SDL3 initialized successfully.");

    ImGui_ImplOpenGL3_Init();
    LOG("ImGui backend for OpenGL initialized successfully.");

    FontLoader::LoadFonts();

    return true;
}

void EditorModule::PreUpdate(float dt)
{
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();

    if (Input::GetKey(SDL_SCANCODE_LCTRL) && !ImGui::IsAnyItemActive())
    {
        if (ImGui::IsKeyPressed(ImGuiKey_Z) && !Input::GetKeyDown(SDL_SCANCODE_LSHIFT)) 
            UndoManager::Get().Undo();
        if (ImGui::IsKeyPressed(ImGuiKey_Y) || (ImGui::IsKeyPressed(ImGuiKey_Z) && Input::GetKeyDown(SDL_SCANCODE_LSHIFT))) 
            UndoManager::Get().Redo();
    }

    ImGuizmo::BeginFrame();

    BuildDockSpace();
    DrawMainMenuBar();
}

void EditorModule::PostUpdate(float dt)
{
    if (showDemoWindow) ImGui::ShowDemoWindow(&showDemoWindow);
}

void EditorModule::EndFrame()
{
    // Render ImGui
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void EditorModule::Destroy()
{
    // Deinit ImGui
    ImGui_ImplOpenGL3_Shutdown();
    LOG("ImGui backend for OpenGL shut down successfully.");
    ImGui_ImplSDL3_Shutdown();
    LOG("ImGui backend for SDL3 shut down successfully.");
    ImPlot::DestroyContext();
    LOG("ImPlot context created successfully.");
    ImGui::DestroyContext();
    LOG("ImGui context created successfully.");
}

void EditorModule::BuildDockSpace()
{
    ImGuiID dockspace_id = ImGui::GetID("Default Dockspace");
    ImGuiViewport* viewport = ImGui::GetMainViewport();

    // Create settings
    if (ImGui::DockBuilderGetNode(dockspace_id) == nullptr)
    {
        ImGui::DockBuilderAddNode(dockspace_id, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(dockspace_id, viewport->Size);

        ImGuiID dock_id_left = 0;
        ImGuiID dock_id_main = dockspace_id;

        ImGui::DockBuilderSplitNode(dock_id_main, ImGuiDir_Left, 0.20f, &dock_id_left, &dock_id_main);

        ImGuiID dock_id_left_top = 0;
        ImGuiID dock_id_left_bottom = 0;

        ImGui::DockBuilderSplitNode(dock_id_left, ImGuiDir_Up, 0.50f, &dock_id_left_top, &dock_id_left_bottom);
        ImGui::DockBuilderDockWindow("Game", dock_id_main);
        ImGui::DockBuilderDockWindow("Properties", dock_id_left_top);
        ImGui::DockBuilderDockWindow("Scene", dock_id_left_bottom);
        ImGui::DockBuilderFinish(dockspace_id);
    }

    // Submit dockspace
    ImGui::DockSpaceOverViewport(dockspace_id, viewport, ImGuiDockNodeFlags_PassthruCentralNode);
}

void EditorModule::DrawMainMenuBar()
{
    if (ImGui::BeginMainMenuBar())
    {
        // Creation of the header menu buttons
        if (ImGui::BeginMenu("File"))
        {
            if (ImGui::MenuItem("Exit")) Engine::Get().QuitEngine();

            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("View"))
        {
            ImGui::Checkbox("Show/Hide Demo Window", &showDemoWindow); // Demo window is not a managed window

            if (auto* windows = WindowsManagerSystem::Get())
                windows->DrawMenuCheckboxes();

            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Help"))
        {
            if (ImGui::MenuItem("Github Documentation"))
            {
                SDL_OpenURL("https://github.com/UPC-GameEngines-BCN-2026/SplitEngine/blob/main/README.md");
            }
            if (ImGui::MenuItem("Report a Bug"))
            {
                SDL_OpenURL("https://github.com/UPC-GameEngines-BCN-2026/SplitEngine/issues");
            }
            if (ImGui::MenuItem("Download Latest"))
            {
                SDL_OpenURL("https://github.com/UPC-GameEngines-BCN-2026/SplitEngine/releases");
            }
            if (ImGui::MenuItem("About"))
            {
                if (auto* windows = WindowsManagerSystem::Get())
                {
                    if (auto* about = windows->GetWindowByName("About"))
                        about->showWindow = !about->showWindow;
                }
            }

            ImGui::EndMenu();
        }

        ImGui::EndMainMenuBar();
    }

    ImGuiViewport* viewport = ImGui::GetMainViewport();
    float toolbarHeight = 20.0f;

    ImGui::SetNextWindowPos(ImVec2(viewport->Pos.x, viewport->Pos.y + toolbarHeight + 2));
    ImGui::SetNextWindowSize(ImVec2(viewport->Size.x, toolbarHeight + 2));
    ImGui::SetNextWindowViewport(viewport->ID);

    ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration |
                            ImGuiWindowFlags_NoMove |
                            ImGuiWindowFlags_NoScrollWithMouse |
                            ImGuiWindowFlags_NoSavedSettings |
                            ImGuiWindowFlags_NoBringToFrontOnFocus;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 4));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);

    if (ImGui::BeginViewportSideBar("##Toolbar", nullptr, ImGuiDir_Up, toolbarHeight + 7, flags))
    {
        float buttonWidth = 30;
        ImGui::SetCursorPosX((ImGui::GetWindowWidth() - buttonWidth) / 2 - buttonWidth);
        const bool inPlayMode = SceneManager::GetState() != GameState::Edit;
        if (ImGui::Button(inPlayMode ? ICON_FA_STOP : ICON_FA_PLAY, ImVec2(buttonWidth, toolbarHeight)))
        {
            if (inPlayMode) SceneManager::RequestStop();
            else SceneManager::RequestPlay();
        }

        ImGui::SameLine();
        if (ImGui::Button(ICON_FA_PAUSE, ImVec2(buttonWidth, toolbarHeight)))
            SceneManager::RequestPause();

        ImGui::SameLine();
        if (ImGui::Button(ICON_FA_ANGLES_RIGHT, ImVec2(buttonWidth, toolbarHeight)) && inPlayMode)
            SceneManager::Get().SetNextFrame();

        ImGui::End();
    }
    ImGui::PopStyleVar(3);
}