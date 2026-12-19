#pragma once

#include <SDL3/SDL.h>
#include <SDL3/SDL_rect.h>
#include <vector>
#include <functional>

#include <Math/Vector2.h>
#include "Modules/Module.h"

#define NUM_MOUSE_BUTTONS 5

namespace Engine
{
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
        Input();
        virtual ~Input();

        void Start() override;
        void PreUpdate(float dt) override;

        static void RefreshSettings();

        static Vector2 GetMouseWorldPos();
        static Vector2 GetMouseScreenPos();
        static Vector2 GetMouseDelta();

        // Holding
        static bool GetKey(int id);

        // Unpressed
        static bool GetKeyUp(int id);

        // Was pressed this frame
        static bool GetKeyDown(int id);

        static float GetAxisValue(SDL_Scancode negative, SDL_Scancode positive, bool clampResult = true);

        // Holding
        static bool GetMouseButton(Uint8 button);

        // Unpressed
        static bool GetMouseButtonUp(Uint8 button);

        // Was pressed this frame
        static bool GetMouseButtonDown(Uint8 button);
        static float GetMouseWheel();

        static bool GetWindowEvent(EventWindow ev);

        // Direct inputs
        static bool SaveEngineKey();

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
}