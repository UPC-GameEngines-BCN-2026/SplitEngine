#include <iostream>
#include <sstream>
#include <iomanip>

#include "Engine.h"
#include <PrintLog/Log.h>
#include <Utility/Timer.h>
#include <Utility/PerfTimer.h>

// Constructor
Engine::Engine() {

    LOG("Constructor Engine::Engine");

    // L2: TODO 3: Measure the amount of ms that takes to execute the Engine constructor and LOG the result
    Timer timer = Timer();
    startupTime = Timer();
    frameTime = PerfTimer();
    lastSecFrameTime = PerfTimer();
    frames = 0;

    // L4: TODO 1: Add the EntityManager Module to the Engine

    // Modules¡
    input = std::make_shared<Input>();

    // Ordered for awake / Start / Update
    // Reverse order of CleanUp
    AddModule(std::static_pointer_cast<Module>(input));

    // L2: TODO 3: Log the result of the timer
    LOG("Timer App Constructor: %f", timer.ReadMSec());
}

// Static method to get the instance of the Engine class, following the singleton pattern
Engine& Engine::GetInstance() {
    static Engine instance; // Guaranteed to be destroyed and instantiated on first use
    return instance;
}

void Engine::AddModule(std::shared_ptr<Module> module) {
    module->Init();
    moduleList.push_back(module);
}

// Called before render is available
void Engine::Awake()
{
    //auto& scene = Engine::GetInstance().scene;

    // L2: TODO 3: Measure the amount of ms that takes to execute the Awake and LOG the result
    Timer timer = Timer();

    LOG("Engine::Awake");

    //L05 TODO 2: Add the LoadConfig() method here
    LoadJSON();

    //Iterates the module list and calls Awake on each module
    for (const auto& module : moduleList) {
        module->Init();
    }

    // L2: TODO 3: Log the result of the timer
    LOG("Timer App Awake(): %f", timer.ReadMSec());
}

// Called before the first frame
void Engine::Start()
{
    // L2: TODO 3: Measure the amount of ms that takes to execute the Start() and LOG the result
    Timer timer = Timer();

    LOG("Engine::Start");

    //Iterates the module list and calls Start on each module
    for (const auto& module : moduleList) {
        module->Start();
    }

    // L2: TODO 3: Log the result of the timer
    LOG("Timer App CleanUp(): %f", timer.ReadMSec());
}

// Called each loop iteration
void Engine::Update()
{
    PrepareUpdate();

    PreUpdate();
    Update();
    PostUpdate();

    FinishUpdate();
}

// Called before quitting
void Engine::CleanUp() {

    // L2: TODO 3: Measure the amount of ms that takes to execute the Start() and LOG the result
    Timer timer = Timer();

    LOG("Engine::CleanUp");

    //Iterates the module list and calls Destroy on each module
    bool result = true;
    for (const auto& module : moduleList) {
        module->Destroy();
    }

    // L2: TODO 3: Log the result of the timer
    LOG("Timer App CleanUp(): %f", timer.ReadMSec());
}

void Engine::PrepareUpdate()
{
    frameTime.Start();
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


// Call modules before each loop iteration
void Engine::PreUpdate()
{
    //Iterates the module list and calls PreUpdate on each module
    for (const auto& module : moduleList) {
        module->PreUpdate(dt);
    }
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
}

// Load config from XML file
bool Engine::LoadJSON()
{


    return true;
}