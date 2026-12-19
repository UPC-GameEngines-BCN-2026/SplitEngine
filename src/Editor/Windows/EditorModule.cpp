#include "EditorModule.h"

#include "Font/FontLoader.h"
#include "Font/IconsFontAwesome6.h"
#include "Widgets/UndoManager.h"
#include "Windows/WindowsManagerSystem.h"
#include "Input/DropHandler.h"

#include <Modules/EngineClass.h>
#include <Scene/SceneManager.h>
#include <Time/Time.h>
#include <Time/Timer.h>
#include <PrintLog/Log.h>

#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_opengl3.h"
#include "imgui_internal.h"
#include "ImGuizmo.h"
#include <implot.h>

namespace Editor
{
    using namespace Engine;

    static bool ToggleButton(const char* label, bool active, ImVec2 size)
    {
        if (active)
        {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f, 0.45f, 0.85f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.30f, 0.55f, 0.95f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.15f, 0.38f, 0.75f, 1.0f));
        }
        const bool pressed = ImGui::Button(label, size);
        if (active) ImGui::PopStyleColor(3);
        return pressed;
    }

    bool EditorModule::Init()
    {
        Timer timer = Timer();

        auto& windowModule = EngineClass::Get().windowModule;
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

        Engine::DropHandler::Get().SetWindowHitTest([](const std::string& name, float x, float y)
            {
                auto* sys = WindowsManagerSystem::Get();
                if (!sys) return false;
                auto* win = sys->GetWindowByName(name);
                return win && win->IsInsideWindow({ x, y });
            });

        LOG("Editor Module Init Timer: ", timer.ReadSec(), "s");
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
        DrawDebugOverlays();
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
                if (ImGui::MenuItem("Exit")) EngineClass::Get().QuitEngine();

                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("View"))
            {
                ImGui::Checkbox("Show/Hide Demo Window", &showDemoWindow); // Demo window is not a managed window

                if (auto* windows = WindowsManagerSystem::Get())
                    windows->DrawMenuCheckboxes();

                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("Debug"))
            {
                ImGui::Checkbox("Time info", &showTimeInfo);
                ImGui::Checkbox("FPS graph", &showFpsGraph);
                ImGui::Separator();

                if (ImGui::MenuItem("Reset overlay positions")) resetOverlayPositions = true;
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
            const GameState state = SceneManager::GetState();
            const bool inPlayMode = state != GameState::Edit;
            const bool isPaused = state == GameState::Pause;
            const ImVec2 buttonSize(30, toolbarHeight);

            ImGui::SetCursorPosX((ImGui::GetWindowWidth() - buttonSize.x) / 2 - buttonSize.x);

            if (ToggleButton(inPlayMode ? ICON_FA_STOP : ICON_FA_PLAY, inPlayMode, buttonSize))
            {
                if (inPlayMode) SceneManager::RequestStop();
                else SceneManager::RequestPlay();
            }

            ImGui::BeginDisabled(!inPlayMode);

            ImGui::SameLine();
            if (ToggleButton(ICON_FA_PAUSE, isPaused, buttonSize)) SceneManager::RequestPause();

            ImGui::SameLine();
            if (ImGui::Button(ICON_FA_ANGLES_RIGHT, buttonSize)) SceneManager::Get().SetNextFrame();

            ImGui::EndDisabled();

            ImGui::End();
        }
        ImGui::PopStyleVar(3);
    }

    void EditorModule::DrawDebugOverlays() const
    {
        const ImGuiViewport* vp = ImGui::GetMainViewport();
        const ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration |
            ImGuiWindowFlags_AlwaysAutoResize |
            ImGuiWindowFlags_NoFocusOnAppearing |
            ImGuiWindowFlags_NoNav |
            ImGuiWindowFlags_NoDocking;

        const float margin = 20.0f;
        const ImGuiCond posCond = resetOverlayPositions ? ImGuiCond_Always : ImGuiCond_FirstUseEver;

        if (showTimeInfo)
        {
            ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x + margin, vp->WorkPos.y + margin), posCond, ImVec2(0.0f, 0.0f));
            ImGui::SetNextWindowBgAlpha(0.6f);
            if (ImGui::Begin("##TimeInfo", nullptr, flags))
            {
                ImGui::Text("Real Time Since Startup: %.2f s", Time::unscaledTime);
                ImGui::Text("Real Time Delta Time:    %.4f s", Time::unscaledDeltaTime);
                ImGui::Text("Game Time:       %.2f s", Time::time);
                ImGui::Text("Game Delta Time: %.4f s", Time::deltaTime);
                ImGui::Text("Frame Count:     %llu", (unsigned long long)Time::frameCount);
                ImGui::Text("Paused:          %s", Time::paused ? "yes" : "no");

                ImGui::SetNextItemWidth(150.0f);
                float scale = Time::timeScale;
                if (ImGui::DragFloat("Time Scale", &scale, 0.5f, 0.0f, 100.0f, "%.2f"))
                    Time::SetTimeScale(scale);
            }
            ImGui::End();
        }

        if (showFpsGraph)
        {
            ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x + vp->WorkSize.x - margin, vp->WorkPos.y + margin), posCond, ImVec2(1.0f, 0.0f));
            ImGui::SetNextWindowBgAlpha(0.6f);
            if (ImGui::Begin("##FpsGraph", nullptr, flags))
            {
                ImGui::Text("FPS: %d", Time::fps);
                ImGui::SetNextItemWidth(150.0f);
                ImGui::DragInt("Target FPS", &Time::targetFrameRate, 1.0f, 0, 240);
                ImGui::PlotLines("FPS", Time::fps_log.data(), (int)Time::fps_log.size(), 0, nullptr, 0.0f, 120.0f, ImVec2(200, 60));
                ImGui::PlotLines("ms", Time::ms_log.data(), (int)Time::ms_log.size(), 0, nullptr, 0.0f, 50.0f, ImVec2(200, 60));
            }
            ImGui::End();
        }
    }
}