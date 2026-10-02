#include "Input.h"
#include "PrintLog/Log.h"

#include <algorithm>

#define MAX_KEYS 300

Input::Input()
{
    //name = "input";

    keyboard = new KeyState[MAX_KEYS];
    memset(keyboard, KEY_IDLE, sizeof(KeyState) * MAX_KEYS);
    memset(mouseButtons, KEY_IDLE, sizeof(KeyState) * NUM_MOUSE_BUTTONS);
    memset(windowEvents, 0, sizeof(windowEvents));
    mouseMotionX = mouseMotionY = mouseX = mouseY = 0;
}

Input::~Input()
{
    delete[] keyboard;
}

//bool Input::Awake()
//{
//    LOG("Init SDL input event system");
//    bool ret = true;
//
//    if (SDL_InitSubSystem(SDL_INIT_EVENTS) != true)
//    {
//        LOG_ERROR("SDL_EVENTS could not initialize! SDL_Error: %s\n", SDL_GetError());
//        ret = false;
//    }
//
//    if (SDL_InitSubSystem(SDL_INIT_GAMEPAD) != true)
//    {
//        LOG_ERROR("SDL_GAMEPAD could not initialize! SDL_Error: %s\n", SDL_GetError());
//    }
//
//    return ret;
//}
//
//bool Input::Start()
//{
//    SDL_StopTextInput(U::window()->window);
//
//    return true;
//}
//
//bool Input::PreUpdate()
//{
//    static SDL_Event event;
//
//    // Keyboard
//    int numKeys = 0;
//    const bool* keys = SDL_GetKeyboardState(&numKeys);
//    for (int i = 0; i < MAX_KEYS; ++i)
//    {
//        if (keys[i] == 1)
//        {
//            keyboard[i] = (keyboard[i] == KEY_IDLE) ? KEY_DOWN : KEY_REPEAT;
//            SDL_ShowCursor();
//        }
//        else
//        {
//            keyboard[i] = (keyboard[i] == KEY_DOWN || keyboard[i] == KEY_REPEAT) ? KEY_UP : KEY_IDLE;
//        }
//    }
//
//    // Mouse
//    for (int i = 0; i < NUM_MOUSE_BUTTONS; ++i)
//    {
//        if (mouseButtons[i] == KEY_DOWN) mouseButtons[i] = KEY_REPEAT;
//        if (mouseButtons[i] == KEY_UP)   mouseButtons[i] = KEY_IDLE;
//    }
//    mouseWheel = 0.0f;
//
//    while (SDL_PollEvent(&event))
//    {
//        switch (event.type)
//        {
//        case SDL_EVENT_QUIT:
//            windowEvents[WE_QUIT] = true;
//            break;
//
//        case SDL_EVENT_WINDOW_HIDDEN:
//        case SDL_EVENT_WINDOW_MINIMIZED:
//        case SDL_EVENT_WINDOW_FOCUS_LOST:
//            windowEvents[WE_HIDE] = true;
//            break;
//
//        case SDL_EVENT_WINDOW_SHOWN:
//        case SDL_EVENT_WINDOW_FOCUS_GAINED:
//        case SDL_EVENT_WINDOW_MAXIMIZED:
//        case SDL_EVENT_WINDOW_RESTORED:
//            windowEvents[WE_SHOW] = true;
//            break;
//
//        case SDL_EVENT_MOUSE_BUTTON_DOWN:
//            if (event.button.button >= 1 && event.button.button <= NUM_MOUSE_BUTTONS)
//                mouseButtons[event.button.button - 1] = KEY_DOWN;
//            lastInputSource = InputSource::KeyboardMouse;
//            SDL_ShowCursor();
//            break;
//
//        case SDL_EVENT_MOUSE_BUTTON_UP:
//            if (event.button.button >= 1 && event.button.button <= NUM_MOUSE_BUTTONS)
//                mouseButtons[event.button.button - 1] = KEY_UP;
//            break;
//
//        case SDL_EVENT_MOUSE_MOTION:
//        {
//            int scale = U::window()->GetScale();
//
//            // Mouse screen position
//            mouseScreenX = (float)event.motion.x;
//            mouseScreenY = (float)event.motion.y;
//
//            // Mouse relative movement
//            mouseMotionX = event.motion.xrel / scale;
//            mouseMotionY = event.motion.yrel / scale;
//
//            // Mouse world position
//            mouseWorldX = (mouseScreenX - U::render()->screenRect.x) / U::render()->renderScale - U::render()->camera.x;
//            mouseWorldY = (mouseScreenY - U::render()->screenRect.y) / U::render()->renderScale - U::render()->camera.y;
//
//            lastInputSource = InputSource::KeyboardMouse;
//            SDL_ShowCursor();
//        }
//        break;
//
//        case SDL_EVENT_MOUSE_WHEEL:
//            mouseWheel += (float)event.wheel.y;
//            lastInputSource = InputSource::KeyboardMouse;
//            SDL_ShowCursor();
//            break;
//        }
//    }
//
//    return true;
//}

bool Input::GetWindowEvent(EventWindow ev) const { return windowEvents[ev]; }

float Input::GetAxisValue(SDL_Scancode negative, SDL_Scancode positive, KeyState keyState, bool clampResult) const
{
    float value = 0.0f;

    // Keyboard
    if (GetKey(negative) == keyState) value -= 1.0f;
    if (GetKey(positive) == keyState) value += 1.0f;

    if (clampResult) return std::clamp(value, -1.0f, 1.0f);

    return value;
}

bool Input::GetMouseButtonUp(Uint8 button)   const { return mouseButtons[button] == KEY_UP; }
bool Input::GetMouseButtonDown(Uint8 button) const { return mouseButtons[button] == KEY_DOWN; }
bool Input::GetMouseButton(Uint8 button)     const { return mouseButtons[button] == KEY_REPEAT; }
float Input::GetMouseWheel() const { return mouseWheel; }