#include "Engine.h"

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

// DevIL
#include <IL/il.h>
#include <IL/ilu.h>
#include <IL/ilut.h>

#include "Input/Input.h"
#include "Utility/ShaderUtils.h"

#include "PrintLog/Log.h"
#include "Windows/ConfigurationWindow.h"
#include "Windows/Console.h"
#include <Windows/AboutWindow.h>
#include "Windows/Config.h"

#include "Math/Vector2.h"
#include "Math/Vector3.h"

#include "Geometry/ModelImporter.h"

#include "Components/CameraComponent.h"
#include "Camera/SceneCameraContoller.h"
#include "Utility/Json.h"

#include <Components/SpriteRenderer.h>

#include "Font/FontLoader.h"
#include <Components/MeshRenderer.h>
#include <Utility/MainThread.h>

// Constructor
Engine::Engine() {

    LOG("Constructor Engine");

    // Measure the amount of ms that takes to execute the Engine constructor and LOG the result
    Timer timer = Timer();

    startupTime = Timer();
    initialTime = PerfTimer();
    frameTime = PerfTimer();
    lastSecFrameTime = PerfTimer();
    frames = 0;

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

    renderSettings = Json::Load<RenderSettings>(rendConfigPath);
    editorSettings = Json::Load<EditorSettings>(editConfigPath);

    // Window Resolution
    SCREEN_WIDTH = renderSettings.screenWidth;
    SCREEN_HEIGHT = renderSettings.screenHeight;
    EDITOR_MODE = editorSettings.editorMode;

    // Modules¡
    input = std::make_shared<Input>();
    sceneManager = std::make_shared<SceneManager>();

    // Ordered for awake / Start / Update
    // Reverse order of CleanUp
    AddModule(std::static_pointer_cast<Module>(input));

    // L2: TODO 3: Log the result of the timer
    LOG("====== Time to Load Engine Constructor : ", timer.ReadMSec(), "ms ======");
}

// Static method to get the instance of the Engine class, following the singleton pattern
Engine& Engine::Get() {
    static Engine instance; // Guaranteed to be destroyed and instantiated on first use
    return instance;
}

void Engine::AddModule(std::shared_ptr<Module> module) {
    module->Init();
    moduleList.push_back(module);
}

bool Engine::Create()
{
    Timer timer = Timer();

    // Init SDL
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        return false;
    }

    ilInit();
    iluInit();
    ilutInit();

    // Setup Min/Major version for using OpenGL 4.6
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);

    // Set Core Profile Mode
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

    // Create OpenGL window using SDL
    SDL_WindowFlags flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_MAXIMIZED;
    std::string title = "Split Engine";
    if (EDITOR_MODE) title.append(" - EDITOR MODE");
    window = SDL_CreateWindow(title.c_str(), SCREEN_WIDTH, SCREEN_HEIGHT, flags);

    windowsManager = WindowsManagerSystem::Get();

    windowsManager->GetWindowByName("Configuration")->SetWindow(window);
    SetConsole(windowsManager->GetConsole()); // Set Console to WindowsManagerSystem so that we can use LOG
    LOG("SDL3 library loaded successfully.");
    LOG("SDL3 initalized successfully.");;

    // Local Space
    SceneCameraController& sceneCamera = windowsManager->GetScene().sceneCamera;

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
    glContext = SDL_GL_CreateContext(window);
    LOG("OpenGL library loaded successfully.");
    if (!glContext)
    {
        SDL_DestroyWindow(window);
        SDL_Quit();
        return -1;
    }
    LOG("OpenGL context created successfully.");

    // Init all OpenGL function pointers at runtime (not linked at compile time)
    gladLoadGL();
    LOG("OpenGL initialized successfully.");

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
        LOG("ImGui context created successfully.");
        ImPlot::CreateContext();
        LOG("ImPlot context created successfully.");
        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls
        io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;         // Enable Docking

        // Setup Platform/Renderer backends
        ImGui_ImplSDL3_InitForOpenGL(window, glContext);
        LOG("ImGui backend for SDL3 initialized successfully.");
        ImGui_ImplOpenGL3_Init();
        LOG("ImGui backend for OpenGL initialized successfully.");


        FontLoader::LoadFonts();
    }

    Config::shaderProgram = LoadShaderProgram("Assets/Shaders/Source.vert", "Assets/Shaders/Source.frag");
    Config::spriteShaderProgram = LoadShaderProgram("Assets/Shaders/Sprite.vert", "Assets/Shaders/Sprite.frag");
    Config::meshShaderProgram = LoadShaderProgram("Assets/Shaders/Mesh.vert", "Assets/Shaders/Mesh.frag");

    //Loading entities test
    //gameObjectManager = std::make_shared<GameObjectManager>();

    auto& scene = std::make_shared<Scene>();
    SceneManager::AddScene(scene);
    SceneManager::ChangeActiveScene(scene->GetId());

    // Creation of the GameObject Main Camera 
    auto& cameraGO = std::make_shared<GameObject>();
    cameraGO->SetName("MainCamera");
    cameraGO->transform->position = { 0.0f, 2.0f, 10.0f };
    cameraGO->AddComponent<CameraComponent>();
    SceneManager::GetActiveScene()->AddGameObject(cameraGO);

    // Creation of the fbx (temporal)
    std::shared_ptr<Model> model = ModelImporter::Load("Assets/Meshes/Watch tower.fbx");
    if (model && !model->meshes.empty())
    {
        auto& gameObject = std::make_shared<GameObject>();
        gameObject->SetName("Tower");
        gameObject->transform->position = { 0.0f, 0.0f, 0.0f };
        gameObject->transform->scale = { 0.2f, 0.2f, 0.2f };
        gameObject->AddComponent<MeshRenderer>();

        auto& renderer = gameObject->GetComponent<MeshRenderer>();
        renderer->meshes = model->meshes;

        for (int i = 0; i < model->meshes.size(); ++i)
            gameObject->AddComponent(renderer->meshes[i]);

        for (auto& m : model->materials)
            renderer->materials.push_back(std::make_shared<Material>(*m));

        for (int i = 0; i < renderer->materials.size(); ++i)
        {
            renderer->materials[i]->Slot(TextureType::Diffuse).SetPath("Assets/Meshes/Watch_tower_Base_color.dds");
            renderer->materials[i]->Slot(TextureType::Ambient).SetPath("Assets/Meshes/Watch_tower_Mixed_AO.png");
            renderer->materials[i]->Slot(TextureType::Normal).SetPath("Assets/Meshes/Watch_tower_Normal.png");
            gameObject->AddComponent(renderer->materials[i]);
        }
        SceneManager::GetActiveScene()->AddGameObject(gameObject);
    }

    // All the creation of the GameObjects must be before this two functions
    SceneManager::GetActiveScene()->Init();
    SceneManager::GetActiveScene()->Start();

    gameWindow = static_cast<GameWindow*>(windowsManager->GetWindowByName("Game"));

    bool shouldRefreshSceneWindow = false;
    bool isRunning = true;

    //Initialize time and counter for framerate operations
    PerfTimer initialTime = PerfTimer();
    int lastSecFrameCount = 0;

    LOG("====== Time to Load Engine Create: ", timer.ReadMSec(), "ms ======");

    return true;
}

// Called before render is available
bool Engine::Awake()
{
    // Measure the amount of ms that takes to execute the Awake and LOG the result
    Timer timer = Timer();

    LOG("Engine Awake");

    // Add the LoadConfig() method here
    LoadJSON();

    // Iterates the module list and calls Awake on each module
    for (const auto& module : moduleList) {
        module->Init();
    }

    // Log the result of the timer
    LOG("====== Time to Load Engine Awake: ", timer.ReadMSec(), "ms ======");

    return true;
}

// Called before the first frame
bool Engine::Start()
{
    // Measure the amount of ms that takes to execute the Start() and LOG the result
    Timer timer = Timer();

    LOG("Engine Start");

    // Iterates the module list and calls Start on each module
    for (const auto& module : moduleList) {
        module->Start();
    }

    // Log the result of the timer
    LOG("====== Time to Load Engine Start: ", timer.ReadMSec(), "ms ======");

    return true;
}

// Called each loop iteration
bool Engine::Update()
{
    bool ret = false;

    ret = PrepareUpdate();

    if (ret) ret = PreUpdate();
    if (ret)
    {
        DoUpdate();
        PostUpdate();
        FinishUpdate();
    }

    return ret;
}

bool Engine::PrepareUpdate()
{
    frameTime.Start();

    return true;
}

// Call modules before each loop iteration
bool Engine::PreUpdate()
{
    PerfTimer frameTime = PerfTimer();

    //Iterates the module list and calls PreUpdate on each module
    for (const auto& module : moduleList) {
        module->PreUpdate(dt);
    }

    // INPUT
    if (input->GetWindowEvent(WE_QUIT)) return false;

    // Update all entites
    /*SceneManager::GetActiveScene()->PreUpdate(Config::dt / 1000.0f);
    SceneManager::GetActiveScene()->Update(Config::dt / 1000.0f);
    SceneManager::GetActiveScene()->PostUpdate(Config::dt / 1000.0f);*/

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
                if (ImGui::MenuItem("Exit")) return false;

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
    }

    return true;
}

// Call modules on each loop iteration
void Engine::DoUpdate()
{
    //Iterates the module list and calls Update on each module
    for (const auto& module : moduleList) {
        module->Update(dt);
    }
}

// Call modules after each loop iteration
void Engine::PostUpdate()
{
    for (const auto& module : moduleList) {
        module->PostUpdate(dt);
    }

    if (showDemoWindow) ImGui::ShowDemoWindow();

    // Draw all the windows managed by the WindowsManagerSystem
    windowsManager->DrawWindows();

    // Draws all the Game Objects & the Scene Window
    windowsManager->GetScene().BeginRender();
    SceneManager::GetActiveScene()->Render(windowsManager->GetScene().GetView(), windowsManager->GetScene().GetProjection());
    windowsManager->GetScene().EndRender();

    // Draws in the Game Window
    gameWindow->Render();

    // Render ImGui
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    // Swap window
    SDL_GL_SwapWindow(window);

    // FRAME CONTROL
    // Cap the framerate
    double currentDt = frameTime.ReadMs(); // Get Delta Time
    float maxFrameDuration = 1000.0f / Config::targetFrameRate;

    lastSecFrameCount++;

    if (Config::targetFrameRate > 0 && currentDt < maxFrameDuration) {
        Uint32 delay = (Uint32)(maxFrameDuration - currentDt);
        SDL_Delay(delay);
    }

    Config::dt = frameTime.ReadMs(); // Delta Time of current frame
    if (Config::ms_log.size() == 30) {
        Config::ms_log.erase(Config::ms_log.begin());
    }
    Config::ms_log.push_back(Config::dt);

    // Updates current FPS every second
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

void Engine::FinishUpdate()
{
    // L03: TODO 1: Cap the framerate of the gameloop
    double currentDt = frameTime.ReadMs();
    float maxFrameDuration = 1000.0f / targetFrameRate;
    if (targetFrameRate > 0 && currentDt < maxFrameDuration) {
        Uint32 delay = (Uint32)(maxFrameDuration - currentDt);

        // L03: TODO 2: Measure accurately the amount of time SDL_Delay() actually waits compared to what was expected
        PerfTimer delayTimer = PerfTimer();
        SDL_Delay(delay);
        //Measure accurately the amount of time SDL_Delay() actually waits compared to what was expected
        //LOG("We waited for %I32u ms and got back in %f ms",delay,delayTimer.ReadMs()); // Uncomment this line to see the results
    }

    // L2: TODO 4: Calculate:

    // Amount of frames since startup
    frameCount++;

    // Amount of time since game start (use a low resolution timer)
    secondsSinceStartup = startupTime.ReadSec();

    // Amount of ms took the last update (dt)
    dt = (float)frameTime.ReadMs();
    dt = std::min(dt, 40.0f); // Set the minimum to 40ms for bugs when loading or moving the window

    // Amount of frames during the last second
    lastSecFrameCount++;

    // Average FPS for the whole game life
    if (lastSecFrameTime.ReadMs() > 1000) {
        lastSecFrameTime.Start();
        averageFps = (averageFps + lastSecFrameCount) / 2;
        framesPerSecond = lastSecFrameCount;
        lastSecFrameCount = 0;
    }
}

// Called before quitting
bool Engine::CleanUp() {

    // Measure the amount of ms that takes to execute the Start() and LOG the result
    Timer timer = Timer();

    LOG("Engine CleanUp");

    // Iterates the module list and calls Destroy on each module
    bool result = true;
    for (const auto& module : moduleList) {
        module->Destroy();
    }

    // Clears all the tasks
    MainThread::ClearTasks();

    // Cleans all the Game Objects & deletes the Shader Program
    SceneManager::GetActiveScene()->Destroy();
    glDeleteProgram(Config::shaderProgram);

    if (EDITOR_MODE) {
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

    // DeInit SDL
    SDL_GL_DestroyContext(glContext);

    LOG("SDL context destroyed successfully.");
    SDL_DestroyWindow(window);
    SDL_Quit();

    // Log the result of the timer
    LOG("====== Time to Load Engine Clean Up: ", timer.ReadMSec(), "ms ======");

    return true;
}

// Load config from XML file
bool Engine::LoadJSON()
{
    

    return true;
}