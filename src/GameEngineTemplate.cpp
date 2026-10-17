#pragma region New Main

#include <Interfaces/Engine.h>

int main(int argc, char* argv[]) {

    LOG("Engine starting ...");

    //Initializes the engine state
    Engine::EngineState state = Engine::EngineState::CREATE;

    while (state != Engine::EngineState::EXIT)
    {
        switch (state)
        {
            // Allocate the engine
        case Engine::EngineState::CREATE:
            LOG("============= CREATION PHASE =============");
            if (Engine::Get().Create() == true)
                state = Engine::EngineState::AWAKE;
            else
            {
                LOG_ERROR("Awake failed");
                state = Engine::EngineState::FAIL;
            }

            break;

            // Awake all modules
        case Engine::EngineState::AWAKE:
            LOG("============= AWAKE PHASE =============");
            if (Engine::Get().Awake() == true)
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
            if (Engine::Get().Start() == true)
            {
                state = Engine::EngineState::LOOP;
                LOG("============= UPDATE PHASE =============");
            }
            else
            {
                state = Engine::EngineState::FAIL;
                LOG_ERROR("Start failed");
            }
            break;

            // Loop all modules until we are asked to leave
        case Engine::EngineState::LOOP:
            if (Engine::Get().Update() == false)
                state = Engine::EngineState::CLEAN;
            break;

            // Cleanup allocated memory
        case Engine::EngineState::CLEAN:
            LOG("============= CLEANUP PHASE =============");
            if (Engine::Get().CleanUp() == true)
                state = Engine::EngineState::EXIT;
            else state = Engine::EngineState::FAIL;

            break;

            // Exit with errors and shame
        case Engine::EngineState::FAIL:
            LOG_ERROR("Exiting with errors");
            state = Engine::EngineState::EXIT;
            return false;
        }
    }

    LOG("============= Closing Engine =============");

    return true;
}

#pragma endregion