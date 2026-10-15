#pragma once

#include <SDL3/SDL.h>
#include <SDL3/SDL_rect.h>
#include <vector>
#include <functional>

#include <Math/Vector2.h>
#include "Interfaces/Module.h"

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


class Input : public Module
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

    void Init() override;
    void Start() override;
    void PreUpdate(float dt) override;
    void Update(float dt) override;
    void PostUpdate(float dt) override;
    void Render(const Matrix4x4& view, const Matrix4x4& projection) override;
    void Enable() override;
    void Disable() override;
    void Destroy() override;

    static void RefreshSettings();

    static Vector2 GetMouseWorldPos();
    static Vector2 GetMouseScreenPos();
    static Vector2 GetMouseDelta();

    static bool GetKey(int id);
    static bool GetKeyUp(int id);
    static bool GetKeyDown(int id);

    static float GetAxisValue(SDL_Scancode negative, SDL_Scancode positive, bool clampResult = true);

    static bool GetMouseButton(Uint8 button);
    static bool GetMouseButtonUp(Uint8 button);
    static bool GetMouseButtonDown(Uint8 button);
    static float GetMouseWheel();

    static bool GetWindowEvent(EventWindow ev);

private:
    static const char* jsonPath;
    static bool editorMode;

    static bool windowEvents[WE_COUNT];

    static KeyState keyboard[SDL_SCANCODE_COUNT];
    static KeyState mouseButtons[NUM_MOUSE_BUTTONS];

    static float mouseMotionX, mouseMotionY;
    static float mouseWheel;

    static float mouseScreenX, mouseScreenY;
    static float mouseWorldX, mouseWorldY;

    static float prevMouseX, prevMouseY;
    static bool  mouseInitialized;
};