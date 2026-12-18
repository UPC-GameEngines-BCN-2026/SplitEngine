#include "Input.h"
#include "PrintLog/Log.h"
/*Engine should not include Editor classes*/ #include "../Editor/Windows/Config.h"

#include <algorithm>
#include <imgui_impl_sdl3.h>
#include <Utility/Json.h>
#include <Utility/EditorSettings.h>
#include "DropHandler.h"
#include <Utility/Timer.h>

#define MAX_KEYS 300

namespace Engine
{
    bool Input::windowEvents[WE_COUNT] = { false };

    KeyState Input::keyboard[SDL_SCANCODE_COUNT] = { KEY_IDLE };
    KeyState Input::mouseButtons[NUM_MOUSE_BUTTONS] = { KEY_IDLE };

    float Input::mouseMotionX = 0.0f;
    float Input::mouseMotionY = 0.0f;
    float Input::mouseWheel = 0.0f;

    float Input::mouseScreenX = 0.0f;
    float Input::mouseScreenY = 0.0f;

    float Input::mouseWorldX = 0.0f;
    float Input::mouseWorldY = 0.0f;

    float Input::prevMouseX = 0.0f;
    float Input::prevMouseY = 0.0f;
    bool  Input::mouseInitialized = false;

    const char* Input::jsonPath = "Data/editor_settings.json";
    bool Input::editorMode = false;

    Input::Input() : Module() {}
    Input::~Input() {}

    void Input::Start()
    {
        Timer timer = Timer();

        if (SDL_InitSubSystem(SDL_INIT_EVENTS) != true)
        {
            LOG_ERROR("SDL_EVENTS could not initialize! SDL_Error: %s\n", SDL_GetError());
        }

        if (SDL_InitSubSystem(SDL_INIT_GAMEPAD) != true)
        {
            LOG_ERROR("SDL_GAMEPAD could not initialize! SDL_Error: %s\n", SDL_GetError());
        }

        float mx, my;
        SDL_GetMouseState(&mx, &my);

        mouseScreenX = prevMouseX = mx;
        mouseScreenY = prevMouseY = my;

        mouseWorldX = mouseScreenX;
        mouseWorldY = mouseScreenY;

        mouseInitialized = true;

        RefreshSettings();

        LOG("Input Start Timer: ", timer.ReadMSec(), "ms");
    }

    void Input::PreUpdate(float dt)
    {
        mouseWheel = 0.0f;
        mouseMotionX = mouseMotionY = 0.0f;
        std::memset(windowEvents, 0, sizeof(windowEvents));

        for (int i = 0; i < NUM_MOUSE_BUTTONS; ++i)
        {
            if (mouseButtons[i] == KEY_DOWN)    mouseButtons[i] = KEY_REPEAT;
            else if (mouseButtons[i] == KEY_UP) mouseButtons[i] = KEY_IDLE;
        }

        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            if (editorMode) ImGui_ImplSDL3_ProcessEvent(&event);

            switch (event.type)
            {
            case SDL_EVENT_QUIT:
                windowEvents[WE_QUIT] = true;
                break;

            case SDL_EVENT_WINDOW_HIDDEN:
            case SDL_EVENT_WINDOW_MINIMIZED:
            case SDL_EVENT_WINDOW_FOCUS_LOST:
                windowEvents[WE_HIDE] = true;
                break;

            case SDL_EVENT_WINDOW_SHOWN:
            case SDL_EVENT_WINDOW_FOCUS_GAINED:
                windowEvents[WE_SHOW] = true;
                mouseInitialized = false;
                break;
            case SDL_EVENT_WINDOW_MAXIMIZED:
            case SDL_EVENT_WINDOW_RESTORED:
                windowEvents[WE_SHOW] = true;
                break;

            case SDL_EVENT_MOUSE_BUTTON_DOWN:
                if (event.button.button >= 1 && event.button.button <= NUM_MOUSE_BUTTONS)
                    mouseButtons[event.button.button] = KEY_DOWN;
                break;

            case SDL_EVENT_MOUSE_BUTTON_UP:
                if (event.button.button >= 1 && event.button.button <= NUM_MOUSE_BUTTONS)
                    mouseButtons[event.button.button] = KEY_UP;
                break;

            case SDL_EVENT_MOUSE_MOTION:
                mouseScreenX = (float)event.motion.x;
                mouseScreenY = (float)event.motion.y;

                mouseWorldX = mouseScreenX;
                mouseWorldY = mouseScreenY;
                break;

            case SDL_EVENT_MOUSE_WHEEL:
                mouseWheel += (float)event.wheel.y;
                break;
            case SDL_EVENT_DROP_FILE:
                DropHandler::Get().HandleDrop(event.drop);
                break;
            case SDL_EVENT_DROP_POSITION:
                DropHandler::Get().HandleHover(event.drop);
                break;
            }
        }

        if (!mouseInitialized)
        {
            prevMouseX = mouseScreenX;
            prevMouseY = mouseScreenY;
            mouseInitialized = true;
        }
        mouseMotionX = mouseScreenX - prevMouseX;
        mouseMotionY = mouseScreenY - prevMouseY;
        prevMouseX = mouseScreenX;
        prevMouseY = mouseScreenY;

        int numKeys = 0;
        const bool* keys = SDL_GetKeyboardState(&numKeys);
        numKeys = std::min(numKeys, (int)SDL_SCANCODE_COUNT);
        for (int i = 0; i < numKeys; ++i)
        {
            if (keys[i])    keyboard[i] = (keyboard[i] == KEY_IDLE || keyboard[i] == KEY_UP) ? KEY_DOWN : KEY_REPEAT;
            else            keyboard[i] = (keyboard[i] == KEY_DOWN || keyboard[i] == KEY_REPEAT) ? KEY_UP : KEY_IDLE;
        }
    }

    void Input::RefreshSettings()
    {
        editorMode = Json::Load<EditorSettings>(jsonPath).editorMode;
    }

    Vector2 Input::GetMouseWorldPos() { return Vector2(mouseWorldX, mouseWorldY); }
    Vector2 Input::GetMouseScreenPos() { return Vector2(mouseScreenX, mouseScreenY); }
    Vector2 Input::GetMouseDelta() { return Vector2(mouseMotionX, mouseMotionY); }

    bool Input::GetKey(int id) { return keyboard[id] == KEY_DOWN || keyboard[id] == KEY_REPEAT; }
    bool Input::GetKeyUp(int id) { return keyboard[id] == KEY_UP; }
    bool Input::GetKeyDown(int id) { return keyboard[id] == KEY_DOWN; }

    bool Input::GetWindowEvent(EventWindow ev) { return windowEvents[ev]; }

    float Input::GetAxisValue(SDL_Scancode negative, SDL_Scancode positive, bool clampResult)
    {
        float value = 0.0f;

        if (GetKey(negative)) value -= 1.0f;
        if (GetKey(positive)) value += 1.0f;

        return clampResult ? std::clamp(value, -1.0f, 1.0f) : value;
    }

    bool Input::GetMouseButtonUp(Uint8 button) { return mouseButtons[button] == KEY_UP; }
    bool Input::GetMouseButtonDown(Uint8 button) { return mouseButtons[button] == KEY_DOWN; }
    bool Input::GetMouseButton(Uint8 button) { return mouseButtons[button] == KEY_DOWN || mouseButtons[button] == KEY_REPEAT; }
    float Input::GetMouseWheel() { return mouseWheel; }

    // Direct inputs
    bool Input::SaveEngineKey() { return GetKey(SDL_SCANCODE_LCTRL) && GetKeyDown(SDL_SCANCODE_S); }
}