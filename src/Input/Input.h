#pragma once

#include <SDL3/SDL.h>
#include <SDL3/SDL_rect.h>
#include <vector>
#include <functional>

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
    Input();
    ~Input();

    // Keyboard
    KeyState GetKey(int id) const { return keyboard[id]; }
    KeyState GetMouseButtonDown(int id) const { return mouseButtons[id - 1]; }
    bool GetWindowEvent(EventWindow ev) const;

    // Input detection
    float GetAxisValue(SDL_Scancode negative, SDL_Scancode positive, KeyState keyState, bool clampResult) const;
    bool GetMouseButtonUp(Uint8 button) const;
    bool GetMouseButtonDown(Uint8 button) const;
    bool GetMouseButton(Uint8 button) const;
    float GetMouseWheel() const;

private:
    bool windowEvents[WE_COUNT];

    KeyState* keyboard;
    KeyState mouseButtons[NUM_MOUSE_BUTTONS];

    int mouseMotionX;
    int mouseMotionY;
    int mouseX;
    int mouseY;
    float mouseWheel = 0.0f;

    float mouseScreenX, mouseScreenY;
    float mouseWorldX, mouseWorldY;

    bool currentButtonState[SDL_GAMEPAD_BUTTON_COUNT] = { false };
    bool prevButtonState[SDL_GAMEPAD_BUTTON_COUNT] = { false };
    bool prevAxisState[SDL_GAMEPAD_AXIS_COUNT] = { false };

public:
};