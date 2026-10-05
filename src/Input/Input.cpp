#include "Input.h"
#include "PrintLog/Log.h"
#include "Windows/Config.h"

#include <algorithm>
#include <imgui_impl_sdl3.h>
#include <Utility/Json.h>

#define MAX_KEYS 300

bool Input::windowEvents[WE_COUNT];

KeyState* Input::keyboard = new KeyState[MAX_KEYS];
KeyState Input::mouseButtons[NUM_MOUSE_BUTTONS] = { KeyState::KEY_IDLE };

int Input::mouseMotionX;
int Input::mouseMotionY;

float Input::mouseWheel;

float Input::mouseScreenX;
float Input::mouseScreenY;
float Input::mouseWorldX;
float Input::mouseWorldY;

Input::Input()
{
    //name = "input";

    memset(keyboard, KEY_IDLE, sizeof(KeyState) * MAX_KEYS);
    memset(mouseButtons, KEY_IDLE, sizeof(KeyState) * NUM_MOUSE_BUTTONS);
    memset(windowEvents, 0, sizeof(windowEvents));
    mouseMotionX = mouseMotionY = mouseX = mouseY = 0;
}

Input::~Input()
{
    delete[] keyboard;
}

void Input::Start()
{
    LOG("Init SDL input event system");

    if (SDL_InitSubSystem(SDL_INIT_EVENTS) != true)
    {
        LOG_ERROR("SDL_EVENTS could not initialize! SDL_Error: %s\n", SDL_GetError());
    }

    if (SDL_InitSubSystem(SDL_INIT_GAMEPAD) != true)
    {
        LOG_ERROR("SDL_GAMEPAD could not initialize! SDL_Error: %s\n", SDL_GetError());
    }
}

void Input::Update()
{
    SDL_Event event;

    // Keyboard
    int numKeys = 0;
    const bool* keys = SDL_GetKeyboardState(&numKeys);
    for (int i = 0; i < MAX_KEYS; ++i)
    {
        if (keys[i] == 1)
        {
            keyboard[i] = (keyboard[i] == KEY_IDLE) ? KEY_DOWN : KEY_REPEAT;
            SDL_ShowCursor();
        }
        else
        {
            keyboard[i] = (keyboard[i] == KEY_DOWN || keyboard[i] == KEY_REPEAT) ? KEY_UP : KEY_IDLE;
        }
    }

    // Mouse
    for (int i = 0; i < NUM_MOUSE_BUTTONS; ++i)
    {
        if (mouseButtons[i] == KEY_DOWN) mouseButtons[i] = KEY_REPEAT;
        if (mouseButtons[i] == KEY_UP)   mouseButtons[i] = KEY_IDLE;
    }
    mouseWheel = 0.0f;

    while (SDL_PollEvent(&event))
    {
        if (Json::Load<EditorSettings>("Data/editor_settings.json").editorWindow) ImGui_ImplSDL3_ProcessEvent(&event);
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
        case SDL_EVENT_WINDOW_MAXIMIZED:
        case SDL_EVENT_WINDOW_RESTORED:
            windowEvents[WE_SHOW] = true;
            break;

        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            if (event.button.button >= 1 && event.button.button <= NUM_MOUSE_BUTTONS)
                mouseButtons[event.button.button - 1] = KEY_DOWN;
            SDL_ShowCursor();
            break;

        case SDL_EVENT_MOUSE_BUTTON_UP:
            if (event.button.button >= 1 && event.button.button <= NUM_MOUSE_BUTTONS)
                mouseButtons[event.button.button - 1] = KEY_UP;
            break;

        case SDL_EVENT_MOUSE_MOTION:
        {
            // Mouse screen position
            mouseScreenX = (float)event.motion.x;
            mouseScreenY = (float)event.motion.y;

            // Mouse relative movement
            mouseMotionX = event.motion.xrel;
            mouseMotionY = event.motion.yrel;

            // Mouse world position
            mouseWorldX = mouseScreenX;
            mouseWorldY = mouseScreenY;

            SDL_ShowCursor();
        }
        break;

        case SDL_EVENT_MOUSE_WHEEL:
            mouseWheel += (float)event.wheel.y;

            SDL_ShowCursor();
            break;
        }
    }

    return;
}

Vector2 Input::GetMouseWorldPos()
{
    return Vector2(mouseWorldX, mouseWorldY);
}

Vector2 Input::GetMouseScreenPos()
{
    return Vector2(mouseScreenX, mouseScreenY);
}

bool Input::GetWindowEvent(EventWindow ev) { return windowEvents[ev]; }

float Input::GetAxisValue(SDL_Scancode negative, SDL_Scancode positive, KeyState keyState, bool clampResult)
{
    float value = 0.0f;

    // Keyboard
    if (GetKey(negative) == keyState) value -= 1.0f;
    if (GetKey(positive) == keyState) value += 1.0f;

    if (clampResult) return std::clamp(value, -1.0f, 1.0f);

    return value;
}

bool Input::GetMouseButtonUp(Uint8 button)   { return mouseButtons[button] == KEY_UP; }
bool Input::GetMouseButtonDown(Uint8 button) { return mouseButtons[button] == KEY_DOWN; }
bool Input::GetMouseButton(Uint8 button)     { return mouseButtons[button] == KEY_REPEAT; }
float Input::GetMouseWheel() { return mouseWheel; }