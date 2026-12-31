#pragma region New Main

#include <Modules/EngineClass.h>
#include <Windows/EditorModule.h>
#include "Windows/WindowsManagerSystem.h"
#include <PrintLog/Log.h>
#include <SDL3/SDL.h>
#include <Importers/RegisterImporters.h>

int main(int argc, char* argv[])
{
    using Engine::EngineClass;

    LOG("Engine starting ...");

    // Initializes the engine state
    EngineClass::EngineState state = EngineClass::EngineState::CREATE;
    Editor::RegisterImporters();

    while (state != EngineClass::EngineState::EXIT)
    {
        switch (state)
        {
            // Allocate the engine
        case EngineClass::EngineState::CREATE:
            LOG("============= CREATION PHASE =============");
            if (EngineClass::Get().Create())
            {
                auto& engine = EngineClass::Get();
                if (engine.GetEditorMode())
                {
                    engine.AddModule<Editor::EditorModule>();
                    engine.AddModule<Editor::WindowsManagerSystem>();
                }
                state = EngineClass::EngineState::AWAKE;
            }
            else
            {
                LOG_ERROR("Create failed");
                state = EngineClass::EngineState::FAIL;
            }
            break;

            // Awake all modules
        case EngineClass::EngineState::AWAKE:
            LOG("============= AWAKE PHASE =============");
            if (EngineClass::Get().Awake())
                state = EngineClass::EngineState::START;
            else
            {
                LOG_ERROR("Awake failed");
                state = EngineClass::EngineState::FAIL;
            }
            break;

            // Call all modules before first frame
        case EngineClass::EngineState::START:
            LOG("============= START PHASE =============");
            if (EngineClass::Get().Start())
            {
                state = EngineClass::EngineState::LOOP;
                LOG("============= UPDATE PHASE =============");
            }
            else
            {
                LOG_ERROR("Start failed");
                state = EngineClass::EngineState::FAIL;
            }
            break;

            // Loop all modules until we are asked to leave
        case EngineClass::EngineState::LOOP:
            if (!EngineClass::Get().Update())
                state = EngineClass::EngineState::CLEAN;
            break;

        case EngineClass::EngineState::CLEAN:
            LOG("============= CLEANUP PHASE =============");
            if (EngineClass::Get().CleanUp())
                state = EngineClass::EngineState::EXIT;
            else state = EngineClass::EngineState::FAIL;
            break;

            // Exit with errors and shame
        case EngineClass::EngineState::FAIL:
            LOG_ERROR("Exiting with errors");
            EngineClass::Get().CleanUp();
            return EXIT_FAILURE;
        }
    }

    LOG("============= Closing Engine =============");

    return EXIT_SUCCESS;
}

#pragma endregion