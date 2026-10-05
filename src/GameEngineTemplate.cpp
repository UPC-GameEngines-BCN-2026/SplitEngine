#include <iostream>
#include <sstream>
#include <iomanip>

// OpenGL
#include <glad/glad.h>
#include <SDL3/SDL.h>

// ImGui
#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_opengl3.h"
#include "imgui_internal.h"

#include "ImGuizmo.h"

#include "Utility/ShaderUtils.h"

#include "Input/DropHandler.h"
#include "PrintLog/Log.h"
#include "Windows/ConfigurationWindow.h"
#include "Windows/Console.h"
#include <Windows/AboutWindow.h>
#include <Windows/WindowsManagerSystem.h>
#include "Windows/Config.h"

#include "Math/Vector2.h"
#include "Math/Vector3.h"

#include "Utility/Timer.h"
#include "Utility/PerfTimer.h"
#include "Utility/SelectionManager.h"
#include "Utility/RenderSettings.h"
#include "Utility/EditorSettings.h"

#include "Components/CameraComponent.h"
#include "Camera/SceneCameraContoller.h"
#include "Utility/Json.h"

#include "Scene/SceneManager.h"
#include "Windows/GameWindow.h"
#include <Components/SpriteRenderer.h>

#include "Font/FontLoader.h"

// Setup VS and PS in GLSL
// Move this to a separate file
const char* vertexShaderSource = "\n"
"#version 460 core\n"
"layout (location = 0) in vec3 inPos;\n"
"layout (location = 1) in vec3 inColor;\n"
"out vec3 vertexColor;\n"
"uniform mat4 modelViewProj;\n"
"void main()\n"
"{\n"
"gl_Position = modelViewProj * vec4(inPos, 1.0);\n"
"vertexColor = inColor;\n"
"}\0";

// Move this to a separate file
const char* fragmentShaderSource = "\n"
"#version 460 core\n"
"in vec3 vertexColor;\n"
"uniform float isOutline;\n"
"uniform float brightness;\n"
"out vec4 FragColor;\n"
"void main()\n"
"{\n"
"   FragColor = vec4(vertexColor * brightness, 1.0f) + vec4(isOutline, isOutline, isOutline, isOutline);\n"
"}\0";

#define PI 3.1415926535

//std::shared_ptr<GameObjectManager> gameObjectManager = std::make_shared<GameObjectManager>();
    
int main()
{ 
    const char* rendConfigPath = "Data/render_settings.json";
    const char* editConfigPath = "Data/editor_settings.json";

    if (!Json::Exists(rendConfigPath)) {
        auto& newRenderSettings = RenderSettings();
        Json::Save(rendConfigPath, newRenderSettings);
    }
    
    if (!Json::Exists(editConfigPath)) {
        auto& newEditorSettings = EditorSettings();
        Json::Save(editConfigPath, newEditorSettings);
    }
    
    auto& renderSettings = Json::Load<RenderSettings>(rendConfigPath);
    auto& editorSettings = Json::Load<EditorSettings>(editConfigPath);

    // Window Resolution
    const int SCREEN_WIDTH = renderSettings.screenWidth;
    const int SCREEN_HEIGHT = renderSettings.screenHeight;
    const bool EDITOR_MODE = editorSettings.editorMode;

    // Init SDL
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        return -1;
    }

    // Setup Min/Major version for using OpenGL 4.6
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);

    // Set Core Profile Mode
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

    // Create OpenGL window using SDL
    SDL_WindowFlags flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_MAXIMIZED;
    std::string title = "Split Engine";
    if (EDITOR_MODE) title.append(" - EDITOR MODE");
    SDL_Window* window = SDL_CreateWindow(title.c_str(), SCREEN_WIDTH, SCREEN_HEIGHT, flags);

    WindowsManagerSystem* windowsManager = WindowsManagerSystem::Get();

    windowsManager->GetWindowByName("Configuration")->SetWindow(window);
    SetConsole(windowsManager->GetConsole()); // Set Console to WindowsManagerSystem so that we can use LOG

    SceneWindow& sceneWindow = windowsManager->GetScene();

    // Local Space
    SceneCameraController& sceneCamera = sceneWindow.sceneCamera;

    const char* iconPath = "Assets/Sprites/EngineIcon.bmp";
    SDL_Surface* iconSurface = SDL_LoadBMP(iconPath);
    if (iconSurface == nullptr) LOG_WARNING("Engine Icon not found in ", iconPath);
    else
    {
        SDL_SetWindowIcon(window, iconSurface);
        SDL_DestroySurface(iconSurface);
    }

    // Early out if window not valid
    if (window == nullptr)
    {
        SDL_Quit();
        return -1;
    }

    // OpenGL is context based and thread local
    // Link OpenGL context to SDL, after this you can load OpenGL functions and start rendering
    // Multi-threading -> Define multiple context and make them current
    SDL_GLContext glContext = SDL_GL_CreateContext(window);
    if (!glContext)
    {
        SDL_DestroyWindow(window);
        SDL_Quit();
        return -1;
    }

    // Init all OpenGL function pointers at runtime (not linked at compile time)
    gladLoadGL();

    // I cannot see how it looks if it does :)
    glEnable(GL_LIGHTING);       // Turn on lighting calculations
    glEnable(GL_LIGHT0);         // Enable the first light source
    glEnable(GL_LIGHT1);         // Enable additional lights (up to GL_LIGHT7)

    // Set light properties
    const GLfloat lightColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    GLfloat lightPos[] = { 1.0, 1.0, 1.0, 1.0 };
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightColor);
    glLightfv(GL_LIGHT0, GL_SPECULAR, lightColor);

    // Used for mapping NDC coordinates (-1.0f to 1.0f) to pixel coordinates (e.g. 1920x1080)
    glViewport(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);

    if (EDITOR_MODE) {
        // IMGUI
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImPlot::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls
        io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;         // Enable Docking
    
        // Setup Platform/Renderer backends
        ImGui_ImplSDL3_InitForOpenGL(window, glContext);
        ImGui_ImplOpenGL3_Init();
    
	    FontLoader::LoadFonts();
    }

    // Create & compile vertex and fragment shaders
    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    // Create Program and bind shaders
    Config::shaderProgram = glCreateProgram();
    glAttachShader(Config::shaderProgram, vertexShader);
    glAttachShader(Config::shaderProgram, fragmentShader);
    glLinkProgram(Config::shaderProgram);

    Config::spriteShaderProgram = LoadShaderProgram("Assets/Shaders/Sprite.vert", "Assets/Shaders/Sprite.frag");

    // Delete shaders since we've created a program already and they are contained there
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    //Loading entities test
    //gameObjectManager = std::make_shared<GameObjectManager>();

    auto& scene = std::make_shared<Scene>();
    SceneManager::AddScene(scene);
    SceneManager::ChangeActiveScene(scene->GetId());

    // Creation of the GameObject Main Camera 
    auto cameraGO = std::make_shared<GameObject>();
    cameraGO->SetName("MainCamera");
    cameraGO->transform->position = {0.0f, 2.0f, 10.0f};
    cameraGO->AddComponent<CameraComponent>();
    SceneManager::GetActiveScene()->AddGameObject(cameraGO);

    // For testing SpriteRenderer
    auto square = std::make_shared<GameObject>();
    square->SetName("Square");
    square->transform->position = { 0.0f, 2.0f, 0.0f };
    square->AddComponent<SpriteRenderer>();
    square->GetComponent<SpriteRenderer>()->shaderProgram = Config::spriteShaderProgram;
	square->GetComponent<SpriteRenderer>()->sprite.Load("Assets/Sprites/Square.png");
    SceneManager::GetActiveScene()->AddGameObject(square);

    // All the creation of the GameObjects must be before this two functions
    SceneManager::GetActiveScene()->Init();
    SceneManager::GetActiveScene()->Start();

    //for (auto& go : SceneManager::GetActiveScene()->GetGameObjects()) SelectionManager::Get().Select(go.second); //selects elements created on start

    GameWindow* gameWindow = static_cast<GameWindow*>(windowsManager->GetWindowByName("Game"));

    bool shouldRefreshSceneWindow = false;
    bool isRunning = true;

	bool showDemoWindow = false;

    //Initialize time and counter for framerate operations
    PerfTimer initialTime = PerfTimer();
    int lastSecFrameCount = 0;

    while (isRunning)
    {
        PerfTimer frameTime = PerfTimer();
        // INPUT
        // SDL EVENTS
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            if (EDITOR_MODE) ImGui_ImplSDL3_ProcessEvent(&event);
            if (event.type == SDL_EVENT_QUIT)
            {
                isRunning = false;
            }

            if (event.type == SDL_EVENT_MOUSE_BUTTON_UP && event.button.button == SDL_BUTTON_RIGHT)
            {
            }

            if ((event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_RIGHT))
            {
            }

            if (event.type == SDL_EVENT_DROP_FILE) DropHandler::Get().HandleDrop(event.drop);
            if (event.type == SDL_EVENT_DROP_POSITION) DropHandler::Get().HandleHover(event.drop);
        }

        // SDL KEYS
        int numKeys;
        const bool* keys = SDL_GetKeyboardState(&numKeys);
        /*if (keys[SDL_SCANCODE_LSHIFT])
        {
            if (keys[SDL_SCANCODE_Q]) LOG("This is an info log example");
            if (keys[SDL_SCANCODE_W]) LOG_WARNING("This is a warning log example");
            if (keys[SDL_SCANCODE_E]) LOG_ERROR("This is an error log example");
        }*/

        // UPDATE

        //update all entites
        SceneManager::GetActiveScene()->Update(Config::dt / 1000.0f);

        // Default Framebuffer
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        if (EDITOR_MODE) {
            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplSDL3_NewFrame();
            ImGui::NewFrame();
            ImGuizmo::BeginFrame();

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

            // Creation the main menu bar
            if (ImGui::BeginMainMenuBar())
            {
                // Creation of the header menu buttons
                if (ImGui::BeginMenu("File"))
                {
                    if (ImGui::MenuItem("Exit")) isRunning = false;

                    ImGui::EndMenu();
                }

                if (ImGui::BeginMenu("View"))
                {
                    ImGui::Checkbox("Show/Hide Demo Window", &showDemoWindow); // Demo window is not a managed window, so we handle it here
                    windowsManager->DrawMenuCheckboxes();
                    ImGui::EndMenu();
                }

                if (ImGui::BeginMenu("Help"))
                {
                    if (ImGui::MenuItem("Github Documentation"))
                    {
                        SDL_OpenURL("https://github.com/UPC-GameEngines-BCN-2026/SplitEngine/tree/main/docs");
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
                        windowsManager->GetWindowByName("About")->showWindow = !windowsManager->GetWindowByName("About")->showWindow;
                    }

                    ImGui::EndMenu();
                }

                ImGui::EndMainMenuBar();
            }
            else LOG("Failed to create menu bar");

            if (showDemoWindow) ImGui::ShowDemoWindow();

            // Draw all the windows managed by the WindowsManagerSystem
            windowsManager->DrawWindows();

            // Draws all the Game Objects & the Scene Window
            sceneWindow.BeginRender();
            SceneManager::GetActiveScene()->Render(sceneWindow.GetView(), sceneWindow.GetProjection());
            sceneWindow.EndRender();

            // Draws in the Game Window
            gameWindow->Render();

            // Render ImGui
            ImGui::Render();
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        }

        // Swap window
        SDL_GL_SwapWindow(window);

        // FRAME CONTROL
        //Cap the framerate
        double currentDt = frameTime.ReadMs(); //Get Delta Time
        float maxFrameDuration = 1000.0f / Config::targetFrameRate;

        lastSecFrameCount++;

        if (Config::targetFrameRate > 0 && currentDt < maxFrameDuration) {
            Uint32 delay = (Uint32)(maxFrameDuration - currentDt);
            SDL_Delay(delay);  
        }

        Config::dt = frameTime.ReadMs(); //Delta Time of current frame
        if (Config::ms_log.size() == 30) {
            Config::ms_log.erase(Config::ms_log.begin());
        }
        Config::ms_log.push_back(Config::dt);

        //Updates current FPS every second
        if ((initialTime.ReadMs()) > 1000) {
            initialTime.Start();
            if (Config::fps_log.size() == 30) {
                Config::fps_log.erase(Config::fps_log.begin());
            }
            Config::fps_log.push_back(lastSecFrameCount);
            Config::currentFPS = lastSecFrameCount;
            lastSecFrameCount = 0;
        }
    }

    // Cleans all the Game Objects & deletes the Shader Program
    SceneManager::GetActiveScene()->Destroy();
    glDeleteProgram(Config::shaderProgram);

    if (EDITOR_MODE) {
        // Deinit ImGui
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplSDL3_Shutdown();
        ImPlot::DestroyContext();
        ImGui::DestroyContext();
    }

    // DeInit SDL
    SDL_GL_DestroyContext(glContext);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}