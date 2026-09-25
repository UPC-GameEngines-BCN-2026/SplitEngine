#pragma once

#include "imgui.h"
#include "HardwareInfo.h"

class ConfigurationWindow {
public:
        void draw();

private:
        void drawApplicationTab();
        void drawWindowTab();
        void drawHardwareTab();

        void drawHardwareSpec(const char* label, const char* value, bool wrap = false);
        
        HardwareInfo getHardwareInfo();

        const ImVec4 specsColor = ImVec4(1.0f, 0.85f, 0.3f, 1.0f);
};