#include "Engine.h"

#include <iostream>
#include <sstream>
#include <iomanip>

#include <imgui_impl_opengl3.h>

#include "Input/Input.h"
#include "Utility/ShaderUtils.h"

#include "PrintLog/Log.h"
/*Engine should not include Editor classes*/ #include "../Editor/Windows/ConfigurationWindow.h"
/*Engine should not include Editor classes*/ #include "../Editor/Windows/Console.h"
/*Engine should not include Editor classes*/ #include <../Editor/Windows/AboutWindow.h>
/*Engine should not include Editor classes*/ #include "../Editor/Windows/Config.h"

#include "Math/Vector2.h"
#include "Math/Vector3.h"

#include "Geometry/ModelImporter.h"

#include "Components/CameraComponent.h"
#include "Camera/SceneCameraContoller.h"
#include "Utility/Json.h"

#include <Components/SpriteRenderer.h>

/*Engine should not include Editor classes*/ #include "../Editor/Font/FontLoader.h"
#include <Components/MeshRenderer.h>
#include <Utility/MainThread.h>

#include <Utility/Time.h>
#include <Utility/Timer.h>

#include <Utility/FileSystem.h>


// Constructor
Engine::Engine() 
{
    LOG("Constructor Engine");
}

bool Engine::Create()
{
    Timer timer = Timer();

    SetupFileSystem();

    if (!LoadSettings()) return false;

    SCREEN_WIDTH = renderSettings.screenWidth;
    SCREEN_HEIGHT = renderSettings.screenHeight;
    EDITOR_MODE = editorSettings.editorMode;

    windowModule                            = AddModule<WindowModule>(SCREEN_WIDTH, SCREEN_HEIGHT, EDITOR_MODE);
    renderModule                            = AddModule<RenderModule>();
    input                                   = AddModule<Input>();
    resourceModule                          = AddModule<ResourceModule>();
    if (EDITOR_MODE) editorModule           = AddModule<EditorModule>();
    scriptModule                            = AddModule<ScriptModule>();
    sceneManager                            = AddModule<SceneManager>();
    if (EDITOR_MODE) windowsManagerSystem   = AddModule<WindowsManagerSystem>();

    LOG("====== Time to Load Engine Create: ", timer.ReadMSec(), "ms ======");
    Time::Init();

    return true;
}

bool Engine::Awake()
{
    Timer timer = Timer();

    LOG("Engine Awake");

    for (const auto& module : moduleList) {
        if (!module->Init())
        {
            LOG_ERROR("An init module failed");
            return false;
        }
    }
    SyncLibrary();
    sceneManager->LoadInitialScene();

    LOG("====== Time to Load Engine Awake: ", timer.ReadMSec(), "ms ======");

    return true;
}

bool Engine::Start()
{
    Timer timer = Timer();

    LOG("Engine Start");

    for (const auto& module : moduleList) {
        module->Start();
    }

    LOG("====== Time to Load Engine Start: ", timer.ReadSec(), "s ======");

    return true;
}

bool Engine::Update()
{
    PrepareUpdate();
    PreUpdate();
    DoUpdate();
    PostUpdate();
    EndFrame();
    FinishUpdate();

    return !quitEngine;
}

void Engine::PrepareUpdate()
{
    Time::BeginFrame();
}

void Engine::PreUpdate()
{
    for (const auto& module : moduleList) {
        module->PreUpdate(Time::deltaTime);
    }

    if (input->GetWindowEvent(WE_QUIT)) QuitEngine();
}

void Engine::DoUpdate()
{
    for (const auto& module : moduleList) {
        module->Update(Time::deltaTime);
    }
}

void Engine::PostUpdate()
{
    for (const auto& module : moduleList) {
        module->PostUpdate(Time::deltaTime);
    }
}

void Engine::EndFrame()
{
    for (auto it = moduleList.rbegin(); it != moduleList.rend(); ++it)
        (*it)->EndFrame();
}

void Engine::FinishUpdate()
{
    Time::EndFrame();
}

bool Engine::CleanUp()
{
    Timer timer = Timer();

    LOG("Engine CleanUp");

    for (auto it = moduleList.rbegin(); it != moduleList.rend(); ++it)
        (*it)->Destroy();

    windowsManagerSystem.reset();
    sceneManager.reset();
    scriptModule.reset();
    editorModule.reset();
    resourceModule.reset();
    input.reset();
    renderModule.reset();
    windowModule.reset();

    while (!moduleList.empty())
        moduleList.pop_back();

    LOG("====== Time to Load Engine Clean Up: ", timer.ReadMSec(), "ms ======");

    return true;
}

bool Engine::LoadSettings()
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

    renderSettings = Json::Load<RenderSettings>(rendConfigPath);
    editorSettings = Json::Load<EditorSettings>(editConfigPath);

    return true;
}

void Engine::SetupFileSystem() {
    FileSystem::SetWorkingDirectory(SDL_GetBasePath());

    std::error_code ecA;
    FileSystem::CrateAssetsIfNotExists(ecA);
    if (ecA) LOG_ERROR("Error creating the /Assets folder: %s", ecA.message());

    std::error_code ecL;
    FileSystem::CrateLibraryIfNotExists(ecL);
    if (ecL) LOG_ERROR("Error creating the /Library folder: %s", ecL.message());
}

void Engine::SyncLibrary() {
    std::error_code ecI;
    FileSystem::ImportAssetsIntoLibrary(FileSystem::AssetsPath(ecI), ecI);
    if (ecI) LOG_ERROR("Error importing Assets to the /Library folder: %s", ecI.message());
}