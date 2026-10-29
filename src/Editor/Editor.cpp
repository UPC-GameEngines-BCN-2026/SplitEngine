#pragma region New Main

#include <Interfaces/Engine.h>
#include <PrintLog/Log.h>
#include <filesystem>
#include <SDL3/SDL.h>

static void SetWorkingDirectoryToProjectRoot()
{
    namespace fs = std::filesystem;

    const char* basePath = SDL_GetBasePath();
    if (!basePath) return;

    fs::path dir = fs::path(basePath);

    for (int i = 0; i < 5; ++i)
    {
        if (fs::exists(dir / "Assets"))
        {
            fs::current_path(dir);
            return;
        }
        if (!dir.has_parent_path() || dir == dir.parent_path()) break;
        dir = dir.parent_path();
    }
}

int main(int argc, char* argv[])
{
    LOG("Engine starting ...");

    SetWorkingDirectoryToProjectRoot();

    // Initializes the engine state
    Engine::EngineState state = Engine::EngineState::CREATE;

    while (state != Engine::EngineState::EXIT)
    {
        switch (state)
        {
            // Allocate the engine
        case Engine::EngineState::CREATE:
            LOG("============= CREATION PHASE =============");
            if (Engine::Get().Create())
                state = Engine::EngineState::AWAKE;
            else
            {
                LOG_ERROR("Create failed");
                state = Engine::EngineState::FAIL;
            }
            break;

            // Awake all modules
        case Engine::EngineState::AWAKE:
            LOG("============= AWAKE PHASE =============");
            if (Engine::Get().Awake())
                state = Engine::EngineState::START;
            else
            {
                LOG_ERROR("Awake failed");
                state = Engine::EngineState::FAIL;
            }
            break;

            // Call all modules before first frame
        case Engine::EngineState::START:
            LOG("============= START PHASE =============");
            if (Engine::Get().Start())
            {
                state = Engine::EngineState::LOOP;
                LOG("============= UPDATE PHASE =============");
            }
            else
            {
                LOG_ERROR("Start failed");
                state = Engine::EngineState::FAIL;
            }
            break;

            // Loop all modules until we are asked to leave
        case Engine::EngineState::LOOP:
            if (!Engine::Get().Update())
                state = Engine::EngineState::CLEAN;
            break;

        case Engine::EngineState::CLEAN:
            LOG("============= CLEANUP PHASE =============");
            if (Engine::Get().CleanUp())
                state = Engine::EngineState::EXIT;
            else state = Engine::EngineState::FAIL;
            break;

            // Exit with errors and shame
        case Engine::EngineState::FAIL:
            LOG_ERROR("Exiting with errors");
            Engine::Get().CleanUp();
            return EXIT_FAILURE;
        }
    }

    LOG("============= Closing Engine =============");

    return EXIT_SUCCESS;
}

#pragma endregion