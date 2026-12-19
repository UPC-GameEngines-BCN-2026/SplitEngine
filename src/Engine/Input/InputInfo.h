#pragma once

#include <string>

namespace Engine
{
    struct InputInfo {
        // Mouse input information
        std::string mousePosition = ""; // ImVec2
        std::string mouseDelta = ""; // ImVec2
        std::string mouseWheelDelta = ""; // float
        std::string leftMouseButton = ""; // bool
        std::string rightMouseButton = ""; // bool
        std::string middleMouseButton = ""; // bool
        std::string mouseInsideWindow = ""; // bool

        // Keyboard input information
        std::string lastKey = ""; // std::string
        std::string keysDown = ""; // int
        std::string keysPressed = ""; // int
        std::string keysReleased = ""; // int
        std::string modShift = ""; // bool
        std::string modCtrl = ""; // bool
        std::string modAlt = ""; // bool
        std::string modSuper = ""; // bool
        std::string modCapsLock = ""; // bool
        std::string modNumLock = ""; // bool
        std::string keysPressedList = ""; // std::vector<std::string>

        // Gamepad input information
        bool gamepadConnectedB = false;
        std::string gamePadConnected = ""; // bool
        std::string gamePadName = ""; // std::string
        std::string gamePadLeftStickDelta = ""; // ImVec2
        std::string gamePadRightStickDelta = ""; // ImVec2
        std::string gamePadButtonsPressedList = ""; // std::vector<std::string>

        // Statistics
        std::string eventsThisFrame = ""; // int
        std::string mouseEvents = ""; // int
        std::string keyboardEvents = ""; // int
        std::string gamePadEvents = ""; // int
    };
}