#pragma once

#include <SDL3/SDL.h>
#include <SDL3/SDL_rect.h>
#include <vector>
#include <functional>
#include <Math/Vector2.h>

#define NUM_MOUSE_BUTTONS 5

enum EventWindow
{
    WE_QUIT = 0,
    WE_HIDE = 1,
    WE_SHOW = 2,
    WE_COUNT
};

enum KeyState
{
    KEY_IDLE = 0,
    KEY_DOWN,
    KEY_REPEAT,
    KEY_UP
};


class Input
{
public:
    static Input& Get()
    {
        static Input instance;
        return instance;
    }

    Input(const Input&) = delete;
    Input& operator=(const Input&) = delete;

    Input();
    ~Input();

    static void Start();
    static void Update();

    static Vector2 GetMouseWorldPos();
    static Vector2 GetMouseScreenPos();

    // Keyboard
    static KeyState GetKey(int id) { return keyboard[id]; }
    static KeyState GetMouseButtonDown(int id) { return mouseButtons[id - 1]; }
    static bool GetWindowEvent(EventWindow ev);

    // Input detection
    static float GetAxisValue(SDL_Scancode negative, SDL_Scancode positive, KeyState keyState, bool clampResult);
    static bool GetMouseButtonUp(Uint8 button);
    static bool GetMouseButtonDown(Uint8 button);
    static bool GetMouseButton(Uint8 button);
    static float GetMouseWheel();

private:
    static bool windowEvents[WE_COUNT];

    static KeyState* keyboard;
    static KeyState mouseButtons[NUM_MOUSE_BUTTONS];

    static int mouseMotionX;
    static int mouseMotionY;
    int mouseX;
    int mouseY;
    static float mouseWheel;

    static float mouseScreenX, mouseScreenY;
    static float mouseWorldX, mouseWorldY;

    bool currentButtonState[SDL_GAMEPAD_BUTTON_COUNT] = { false };
    bool prevButtonState[SDL_GAMEPAD_BUTTON_COUNT] = { false };
    bool prevAxisState[SDL_GAMEPAD_AXIS_COUNT] = { false };

public:
};