#include "EngineClass.h"

#include <iostream>
#include <sstream>
#include <iomanip>

#include <imgui_impl_opengl3.h>

#include "Input/Input.h"
#include "Utility/ShaderUtils.h"

#include "PrintLog/Log.h"

#include "Math/Vector2.h"
#include "Math/Vector3.h"

#include "Geometry/ModelImporter.h"

#include "Components/CameraComponent.h"
#include "Camera/SceneCameraContoller.h"
#include "Utility/Json.h"

#include <Components/SpriteRenderer.h>

#include <Components/MeshRenderer.h>
#include <Utility/MainThread.h>

#include <Utility/Time.h>
#include <Utility/Timer.h>

#include <Utility/FileSystem.h>

namespace Engine
{
    // Constructor
    EngineClass::EngineClass()
    {
        LOG("Constructor EngineClass");
    }

    bool EngineClass::Create()
    {
        Timer timer = Timer();

        SetupFileSystem();

        if (!LoadSettings()) return false;

        SCREEN_WIDTH = renderSettings.screenWidth;
        SCREEN_HEIGHT = renderSettings.screenHeight;
        EDITOR_MODE = editorSettings.editorMode;

        windowModule = AddModule<WindowModule>(SCREEN_WIDTH, SCREEN_HEIGHT, EDITOR_MODE);
        renderModule = AddModule<RenderModule>();
        input = AddModule<Input>();
        resourceModule = AddModule<ResourceModule>();
        if (EDITOR_MODE) editorModule = AddModule<EditorModule>();
        scriptModule = AddModule<ScriptModule>();
        sceneManager = AddModule<SceneManager>();
        if (EDITOR_MODE) windowsManagerSystem = AddModule<WindowsManagerSystem>();
        resourceManagerSystem = AddModule<ResourceManager>();

        LOG("====== Time to Load EngineClass Create: ", timer.ReadMSec(), "ms ======");
        Time::Init();

        return true;
    }

    bool EngineClass::Awake()
    {
        Timer timer = Timer();

        LOG("EngineClass Awake");

        for (const auto& module : moduleList) {
            if (!module->Init())
            {
                LOG_ERROR("An init module failed");
                return false;
            }
        }
        SyncLibrary();
        sceneManager->LoadInitialScene();

        syncTask.Start([&]() { SyncLibrary(); }, 1000);

        LOG("====== Time to Load EngineClass Awake: ", timer.ReadMSec(), "ms ======");

        return true;
    }

    bool EngineClass::Start()
    {
        Timer timer = Timer();

        LOG("EngineClass Start");

        for (const auto& module : moduleList) {
            module->Start();
        }

        LOG("====== Time to Load EngineClass Start: ", timer.ReadSec(), "s ======");

        return true;
    }

    bool EngineClass::Update()
    {
        PrepareUpdate();
        PreUpdate();
        DoUpdate();
        PostUpdate();
        EndFrame();
        FinishUpdate();

        return !quitEngine;
    }

    void EngineClass::PrepareUpdate()
    {
        Time::BeginFrame();
    }

    void EngineClass::PreUpdate()
    {
        for (const auto& module : moduleList) {
            module->PreUpdate(Time::deltaTime);
        }

        if (input->GetWindowEvent(WE_QUIT)) QuitEngine();
    }

    void EngineClass::DoUpdate()
    {
        for (const auto& module : moduleList) {
            module->Update(Time::deltaTime);
        }
    }

    void EngineClass::PostUpdate()
    {
        for (const auto& module : moduleList) {
            module->PostUpdate(Time::deltaTime);
        }
    }

    void EngineClass::EndFrame()
    {
        for (auto it = moduleList.rbegin(); it != moduleList.rend(); ++it)
            (*it)->EndFrame();
    }

    void EngineClass::FinishUpdate()
    {
        Time::EndFrame();
    }

    bool EngineClass::CleanUp()
    {
        Timer timer = Timer();

        LOG("EngineClass CleanUp");

        syncTask.Stop();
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

        syncTask.Stop();

        LOG("====== Time to Load EngineClass Clean Up: ", timer.ReadMSec(), "ms ======");

        return true;
    }

    void EngineClass::SaveEditorSettings() const
    {
        const char* editConfigPath = "Data/editor_settings.json";
        Json::Save(editConfigPath, editorSettings);
    }

    bool EngineClass::LoadSettings()
    {
        const char* rendConfigPath = "Data/render_settings.json";
        const char* editConfigPath = "Data/editor_settings.json";

        if (!Json::Exists(rendConfigPath)) {
            RenderSettings newRenderSettings;
            Json::Save(rendConfigPath, newRenderSettings);
        }

        if (!Json::Exists(editConfigPath)) {
            Json::Save(editConfigPath, editorSettings);
        }

        renderSettings = Json::Load<RenderSettings>(rendConfigPath);
        editorSettings = Json::Load<EditorSettings>(editConfigPath);

        return true;
    }

    void EngineClass::SetupFileSystem() {
        FileSystem::SetWorkingDirectory(SDL_GetBasePath());

        std::error_code ecA;
        FileSystem::CrateAssetsIfNotExists(ecA);
        if (ecA) LOG_ERROR("Error creating the /Assets folder: %s", ecA.message());

        std::error_code ecL;
        FileSystem::CrateLibraryIfNotExists(ecL);
        if (ecL) LOG_ERROR("Error creating the /Library folder: %s", ecL.message());
    }

    void EngineClass::SyncLibrary() {
        std::error_code ecI;
        FileSystem::ImportAssetsIntoLibrary(FileSystem::AssetsPath(ecI), ecI);
        if (ecI) LOG_ERROR("Error importing Assets to the /Library folder: ", ecI.message());
        ResourceManager::Get().SaveIfDirty();
    }
}