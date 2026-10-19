#include "Engine.h"

#include <iostream>
#include <sstream>
#include <iomanip>

#include <imgui_impl_opengl3.h>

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

#include <Utility/Time.h>
#include <Utility/Timer.h>

// Constructor
Engine::Engine() 
{
    LOG("Constructor Engine");
}

bool Engine::Create()
{
    Timer timer = Timer();

    // To load scenes, etc.
    if (!LoadSettings()) return false;

    // Window Resolution
    SCREEN_WIDTH = renderSettings.screenWidth;
    SCREEN_HEIGHT = renderSettings.screenHeight;
    EDITOR_MODE = editorSettings.editorMode;

    // Modules
    windowModule                            = AddModule<WindowModule>(SCREEN_WIDTH, SCREEN_HEIGHT, EDITOR_MODE);
    input                                   = AddModule<Input>();
    resourceModule                          = AddModule<ResourceModule>();
    if (EDITOR_MODE) editorModule           = AddModule<EditorModule>();
    sceneManager                            = AddModule<SceneManager>();
    if (EDITOR_MODE) windowsManagerSystem   = AddModule<WindowsManagerSystem>();

    LOG("====== Time to Load Engine Create: ", timer.ReadMSec(), "ms ======");
    Time::Init();

    return true;
}

// Called before render is available
bool Engine::Awake()
{
    // Measure the amount of ms that takes to execute the Awake and LOG the result
    Timer timer = Timer();

    LOG("Engine Awake");

    // Iterates the module list and calls Awake on each module
    for (const auto& module : moduleList) {
        if (!module->Init())
        {
            LOG("An init module failed");
            return false;
        }
    }

    LoadJSONScene();
    LoadScene();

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

// Call modules before each loop iteration
void Engine::PreUpdate()
{
    //Iterates the module list and calls PreUpdate on each module
    for (const auto& module : moduleList) {
        module->PreUpdate(Time::deltaTime);
    }

    // INPUT
    if (input->GetWindowEvent(WE_QUIT)) QuitEngine();
}

// Call modules on each loop iteration
void Engine::DoUpdate()
{
    //Iterates the module list and calls Update on each module
    for (const auto& module : moduleList) {
        module->Update(Time::deltaTime);
    }
}

// Call modules after each loop iteration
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
    if (Input::SaveEngineKey() && !SaveActiveScene()) LOG_ERROR("Could not save the current scene");
    Time::EndFrame();
}

// Called before quitting
bool Engine::CleanUp()
{
    // Measure the amount of ms that takes to execute the Start() and LOG the result
    Timer timer = Timer();

    LOG("Engine CleanUp");

    // Iterates the module list and calls Destroy on each module
    for (auto it = moduleList.rbegin(); it != moduleList.rend(); ++it)
        (*it)->Destroy();

    // Cleans all the Game Objects & deletes the Shader Program
    sceneManager->GetActiveScene()->Destroy();

    windowsManagerSystem.reset();
    sceneManager.reset();
    editorModule.reset();
    resourceModule.reset();
    input.reset();
    windowModule.reset();

    while (!moduleList.empty())
        moduleList.pop_back();

    // Log the result of the timer
    LOG("====== Time to Load Engine Clean Up: ", timer.ReadMSec(), "ms ======");

    return true;
}

// Load config from XML file
bool Engine::LoadSettings()
{
    const char* rendConfigPath = "Data/render_settings.json";
    const char* editConfigPath = "Data/editor_settings.json";

    sceneSaveFile = "Data/SceneFile.json";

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

bool Engine::SaveActiveScene()
{
    auto& gameObjects = SceneManager::Get().GetActiveScene()->GetGameObjects();
    for (auto& g : gameObjects)
    {
        Json::Save(sceneSaveFile, g.second->name);
        Json::Save(sceneSaveFile, g.second->transform->position);
        Json::Save(sceneSaveFile, g.second->transform->rotation);
        Json::Save(sceneSaveFile, g.second->transform->scale);
    }

    LOG("Scene saved without errors");
    return true;
}

bool Engine::LoadJSONScene()
{
    return true;
}

void Engine::LoadScene() const
{
    auto& scene = std::make_shared<Scene>();
    sceneManager->AddScene(scene);
    sceneManager->ChangeActiveScene(scene->GetId());

    // Creation of the GameObject Main Camera 
    auto& cameraGO = std::make_shared<GameObject>();
    cameraGO->SetName("MainCamera");
    cameraGO->transform->position = { 0.0f, 2.0f, 10.0f };
    cameraGO->AddComponent<CameraComponent>();
    sceneManager->GetActiveScene()->AddGameObject(cameraGO);

    // Creation of the fbx (temporal)
    std::shared_ptr<Model> model = ModelImporter::Load("Assets/Meshes/BakerHouse.fbx");
    if (model && !model->meshes.empty())
    {
        auto& gameObject = std::make_shared<GameObject>();
        gameObject->SetName("Baker House");
        gameObject->transform->position = { 0.0f, 0.0f, 0.0f };
        gameObject->transform->scale = { 1.0f, 1.0f, 1.0f };
        gameObject->AddComponent<MeshRenderer>();

        auto& renderer = gameObject->GetComponent<MeshRenderer>();
        renderer->meshes = model->meshes;

        for (int i = 0; i < model->meshes.size(); ++i)
            gameObject->AddComponent(renderer->meshes[i]);

        for (auto& m : model->materials)
            renderer->materials.push_back(std::make_shared<Material>(*m));

        for (int i = 0; i < renderer->materials.size(); ++i)
        {
            renderer->materials[i]->Slot(TextureType::Diffuse).SetPath("Assets/Meshes/Baker_house.png");
            gameObject->AddComponent(renderer->materials[i]);
        }
        sceneManager->GetActiveScene()->AddGameObject(gameObject);
    }

    sceneManager->GetActiveScene()->Init();
    sceneManager->GetActiveScene()->Start();
}