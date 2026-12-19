#include "ConfigurationWindow.h"
#include "WindowRegistry.h"
#include "Time/Time.h"
#include "Modules/EngineClass.h"
#include <PrintLog/Log.h>

#include <glad/glad.h>
#include <SDL3/SDL.h>

#include <string>
#include <cstdio>
#include <cstdint>
#include <chrono>

#ifdef _WIN32
// CPU and RAM usage
#include <windows.h>
#include <pdh.h>
#pragma comment(lib, "pdh.lib")

// GPU and VRAM usage
#include <wrl/client.h>
#include <dxgi1_4.h>
#pragma comment(lib, "dxgi.lib")
using Microsoft::WRL::ComPtr;
#endif

#ifdef __linux__

#endif

namespace Editor
{
	using namespace Engine;

    ConfigurationWindow::ConfigurationWindow()
    {
        this->name = "Configuration";
    }

    void ConfigurationWindow::DrawWindow()
    {
        if (!ImGui::Begin("Configuration")) {
            ImGui::End();
            return;
        }
        ImGui::Text("Options");
        drawApplicationTab();
        drawWindowTab();
        drawHardwareTab();
        drawInputTab();
        ImGui::End();
    }

    void ConfigurationWindow::drawApplicationTab()
    {
        if (ImGui::TreeNodeEx("Application", ImGuiTreeNodeFlags_Framed)) {

            ImGui::AlignTextToFramePadding();
            ImGui::Button("Split Engine"); ImGui::SameLine();
            ImGui::Text("App Name");

            ImGui::AlignTextToFramePadding();
            ImGui::Button("UPC CITM"); ImGui::SameLine();
            ImGui::Text("Organization");

            static int targetFrameRate = 60;
            ImGui::SliderInt("Max FPS", &targetFrameRate, 24, 240);
            static bool unlockFPS = false;
            ImGui::Checkbox("Unlock FPS", &unlockFPS);
            if (unlockFPS) {
                Time::targetFrameRate = 0;
                ImGui::Text("Limit Framerate: None");
            }
            else {
                ImGui::Text("Limit Framerate: %d", targetFrameRate);
                Time::targetFrameRate = targetFrameRate;
            }

            if (Time::fps_log.size() == 0) {
                ImGui::TreePop();
                return;
            }
            char title[25];
            sprintf_s(title, 25, "Framerate %.1f", Time::fps_log[Time::fps_log.size() - 1]);
            ImGui::PlotHistogram("##framerate", &Time::fps_log[0], Time::fps_log.size(), 0, title, 0.0f, 100.0f, ImVec2(310, 100));
            sprintf_s(title, 25, "Milliseconds %.1f", Time::ms_log[Time::fps_log.size() - 1]);
            ImGui::PlotHistogram("##milliseconds", &Time::ms_log[0], Time::ms_log.size(), 0, title, 0.0f, 44.0f, ImVec2(310, 100));

            ImGui::TreePop();
        }
    }

    void ConfigurationWindow::drawWindowTab()
    {
        if (ImGui::TreeNodeEx("Window", ImGuiTreeNodeFlags_Framed))
        {
            // Active
            ImGui::Checkbox("Active", &windowActive);

            // Icon
            ImGui::Text("Icon");
            ImGui::SameLine();

            // Creates a dropdown menu
            const char* icons[] = { "*default*", "Ns 1", "Ns 2" }; // Not sure which is the final purpouse but this is what I've found
            if (ImGui::Combo("##Icon", &selectedIcon, icons, IM_ARRAYSIZE(icons)))
            {
                if (window && selectedIcon > 0)
                {
                    static const char* iconPaths[] = { nullptr, "Assets/icon1.bmp", "Assets/icon2.bmp" };
                    if (SDL_Surface* icon = SDL_LoadBMP(iconPaths[selectedIcon]))
                    {
                        SDL_SetWindowIcon(window, icon);
                        SDL_DestroySurface(icon);
                    }
                }
            }

            // Brightness
            float brightness = RenderModule::Get().GetAmbientStrength();
            if (ImGui::SliderFloat("Brightness", &brightness, 0.0f, 1.0f, "%.3f"))
                RenderModule::Get().SetAmbientStrength(brightness);

            if (width != lastWidth || height != lastHeight)
            {
                size[0] = lastWidth = width;
                size[1] = lastHeight = height;
            }

            ImGui::InputInt2("Size", size);
            ImGui::SameLine();

            if (ImGui::Button("Apply"))
            {
                size[0] = std::clamp(size[0], 320, 3840);
                size[1] = std::clamp(size[1], 240, 2160);
                EngineClass::Get().windowModule->SetSize(size[0], size[1]);
            }

            // Refresh rate
            ImGui::Text("Refresh rate: %d", Time::fps);

            // Fullscreen
            if (ImGui::Checkbox("Fullscreen", &fullscreen))
            {
                SDL_SetWindowFullscreen(window, fullscreen);
            }
            ImGui::SameLine();

            // Resizable
            if (ImGui::Checkbox("Resizable", &resizable))
            {
                SDL_SetWindowResizable(window, resizable);
            }

            // Borderless
            if (ImGui::Checkbox("Borderless", &borderless))
            {
                SDL_SetWindowBordered(window, !borderless);
            }

            // Borderless
            if (ImGui::Button("Maximize"))
            {
                SDL_MaximizeWindow(window);
            }

            ImGui::TreePop();
        }
    }

    // Holds CPU and RAM information.
    struct CpuInfo {
        float cpuUsagePercentage = 0.f;
        uint64_t totalRamAvailable = 0;
        uint64_t ramUsage = 0;
    };

    // Holds GPU and VRAM information.
    struct GpuInfo {
        bool idsValid = false;
        bool memValid = false;
        unsigned int vendorId = 0;
        unsigned int deviceId = 0;
        uint64_t budgetBytes = 0;
        uint64_t usageBytes = 0;
        uint64_t availableBytes = 0;
        uint64_t reservedBytes = 0;
    };

    static std::vector<float> cpuTimes;
    static std::vector<float> cpuUsages;
    static std::vector<float> ramUsages;

    static void updateCpuHistory(float time, float cpuUsage, float ramUsage) {
        constexpr size_t MaxSamples = 8000;

        cpuTimes.push_back(time);
        cpuUsages.push_back(cpuUsage);
        ramUsages.push_back(ramUsage);

        if (cpuTimes.size() > MaxSamples) {
            cpuTimes.erase(cpuTimes.begin());
            cpuUsages.erase(cpuUsages.begin());
            ramUsages.erase(ramUsages.begin());
        }
    }

#ifdef _WIN32
    static bool cpuQueryInitialized = false;
    static PDH_HQUERY cpuQuery;
    static PDH_HCOUNTER cpuTotal;
    static double cachedCpuUsage = 0.0;
    static std::chrono::steady_clock::time_point lastSampleTime;

    static void initQuery() {
        PdhOpenQuery(NULL, 0, &cpuQuery);
        PdhAddEnglishCounter(cpuQuery, "\\Processor(_Total)\\% Processor Time", 0, &cpuTotal);
        PdhCollectQueryData(cpuQuery);
        lastSampleTime = std::chrono::steady_clock::now();
    }

    static CpuInfo getPdhCpuInfo() {
        CpuInfo info;

        if (!cpuQueryInitialized) {
            initQuery();
            cpuQueryInitialized = true;
        }

        auto now = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastSampleTime).count();

        // Only resample once per second
        if (elapsed >= 1000) {
            PdhCollectQueryData(cpuQuery);
            PDH_FMT_COUNTERVALUE counterVal;
            PdhGetFormattedCounterValue(cpuTotal, PDH_FMT_DOUBLE, NULL, &counterVal);
            cachedCpuUsage = counterVal.doubleValue;
            lastSampleTime = now;
        }

        info.cpuUsagePercentage = cachedCpuUsage;

        // RAM usage is cheap, fine to query every frame
        MEMORYSTATUSEX statex;
        statex.dwLength = sizeof(statex);
        GlobalMemoryStatusEx(&statex);
        info.totalRamAvailable = statex.ullTotalPhys / (1024 * 1024);
        info.ramUsage = (statex.ullTotalPhys - statex.ullAvailPhys) / (1024 * 1024);

        updateCpuHistory(ImGui::GetTime(), info.cpuUsagePercentage, info.ramUsage);

        return info;
    }

    // Queries GPU information using DXGI on Windows.
    static GpuInfo getDxgiGpuInfo()
    {
        GpuInfo info;

        ComPtr<IDXGIFactory4> factory;
        if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))) return info;

        ComPtr<IDXGIAdapter1> adapter1;
        if (FAILED(factory->EnumAdapters1(0, &adapter1))) return info;

        DXGI_ADAPTER_DESC1 desc{};
        adapter1->GetDesc1(&desc);
        info.vendorId = desc.VendorId;
        info.deviceId = desc.DeviceId;
        info.idsValid = true;

        ComPtr<IDXGIAdapter3> adapter3;
        if (FAILED(adapter1.As(&adapter3))) return info;

        DXGI_QUERY_VIDEO_MEMORY_INFO memInfo{};
        if (SUCCEEDED(adapter3->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &memInfo))) {
            info.budgetBytes = memInfo.Budget;
            info.usageBytes = memInfo.CurrentUsage;
            info.availableBytes = memInfo.AvailableForReservation;
            info.reservedBytes = memInfo.CurrentReservation;
            info.memValid = true;
        }

        return info;
    }
#endif

#ifdef __linux__

    // TODO: Queries CPU information on Linux.
    static CpuInfo getLinuxCpuInfo() {
        return CpuInfo();
    }

    // TODO: Queries GPU information on Linux.
    static GpuInfo getLinuxGpuInfo() {
        return GpuInfo();
    }

#endif

    static std::string bytesToMb(uint64_t bytes)
    {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "%.1f Mb", bytes / (1024.0 * 1024.0));
        return buf;
    }

    // Queries and returns hardware information including CPU count, RAM size, CPU capabilities, GPU brand, and VRAM usage.
    HardwareInfo ConfigurationWindow::getHardwareInfo() {
        HardwareInfo info;

        CpuInfo cpuInfo;
        GpuInfo gpuInfo;
#ifdef _WIN32
        cpuInfo = getPdhCpuInfo();
        gpuInfo = getDxgiGpuInfo();
#elif defined(__linux__)
        cpuInfo = getLinuxCpuInfo();
        gpuInfo = getLinuxGpuInfo();
#endif

        // CPUs, RAM and Caps -> using SDL
        const int cpuCount = SDL_GetNumLogicalCPUCores();
        const int cacheLineSize = SDL_GetCPUCacheLineSize();
        char cpuBuf[64];
        snprintf(cpuBuf, sizeof(cpuBuf), "%d (Cache: %dkb)", cpuCount, cacheLineSize);
        info.cpus = cpuBuf;

        const int ramMb = SDL_GetSystemRAM();
        char ramBuf[32];
        std::snprintf(ramBuf, sizeof(ramBuf), "%.1fGb", ramMb / 1024.0f);
        info.ram = ramBuf;

        std::string caps;
        //if (SDL_HasRDTSC()) caps += "RDTSC,";
        if (SDL_HasMMX()) caps += "MMX,";
        if (SDL_HasSSE()) caps += "SSE,";
        if (SDL_HasSSE2()) caps += "SSE2,";
        if (SDL_HasSSE3()) caps += "SSE3,";
        if (SDL_HasSSE41()) caps += "SSE41,";
        if (SDL_HasSSE42()) caps += "SSE42,";
        if (SDL_HasAVX()) caps += "AVX,";
        if (SDL_HasAVX2()) caps += "AVX2,";

        if (caps.size() > 0) caps.pop_back();

        info.caps = caps;

        // GPU brand -> using GLAD
        const GLubyte* rendererByte = glGetString(GL_RENDERER);
        info.brand = rendererByte ? reinterpret_cast<const char*>(rendererByte) : "Unknown";

        // GPU info -> using DXGI (Windows) or ??? (Linux)
        info.gpu = "N/A";
        info.vramBudget = "N/A";
        info.vramUsage = "N/A";
        info.vramAvailable = "N/A";
        info.vramReserved = "N/A";

        if (gpuInfo.idsValid) {
            char gpuBuf[64];
            std::snprintf(gpuBuf, sizeof(gpuBuf), "vendor %u device %u", gpuInfo.vendorId, gpuInfo.deviceId);
            info.gpu = gpuBuf;
        }
        if (gpuInfo.memValid) {
            info.vramBudget = bytesToMb(gpuInfo.budgetBytes);
            info.vramUsage = bytesToMb(gpuInfo.usageBytes);
            info.vramAvailable = bytesToMb(gpuInfo.availableBytes);
            info.vramReserved = bytesToMb(gpuInfo.reservedBytes);

            info.vramBudgetBytes = gpuInfo.budgetBytes;
            info.vramUsageBytes = gpuInfo.usageBytes;
            info.vramAvailableBytes = gpuInfo.availableBytes;
            info.vramReservedBytes = gpuInfo.reservedBytes;
        }

        char buf[32];
        std::snprintf(buf, sizeof(buf), "%.1f %%", cpuInfo.cpuUsagePercentage);
        info.cpuUsagePercentageStr = buf;

        std::snprintf(buf, sizeof(buf), "%.1f Gb", cpuInfo.ramUsage / 1024.f);
        info.ramUsageStr = buf;

        info.cpuUsagePercentage = cpuInfo.cpuUsagePercentage;
        info.totalRamAvailable = cpuInfo.totalRamAvailable;
        info.ramUsage = cpuInfo.ramUsage;

        return info;
    }

    static std::string lastKey = "N/A";
    static SDL_Gamepad* gamePad = nullptr;

    static void TryOpenFirstController()
    {
        if (gamePad) return;

        int count = 0;
        SDL_JoystickID* ids = SDL_GetGamepads(&count);
        if (ids)
        {
            for (int i = 0; i < count; ++i)
            {
                gamePad = SDL_OpenGamepad(ids[i]);
                if (gamePad) break;
            }
            SDL_free(ids);
        }
    }

    static float NormalizeAxis(Sint16 raw, Sint16 deadzone = 8000)
    {
        if (raw > -deadzone && raw < deadzone) return 0.0f;
        return (float)raw / (raw < 0 ? 32768.0f : 32767.0f);
    }

    static std::vector<float> eventTimes;
    static std::vector<float> totalEvents;
    static std::vector<float> mouseEvents;
    static std::vector<float> keyboardEvents;
    static std::vector<float> gamepadEvents;

    static void updateEventHistory(float time, int mouse, int keyboard, int gamepad) {
        constexpr size_t MaxSamples = 8000;

        eventTimes.push_back(time);
        totalEvents.push_back(mouse + keyboard + gamepad);
        mouseEvents.push_back(mouse);
        keyboardEvents.push_back(keyboard);
        gamepadEvents.push_back(gamepad);

        if (eventTimes.size() > MaxSamples) {
            eventTimes.erase(eventTimes.begin());
            totalEvents.erase(totalEvents.begin());
            mouseEvents.erase(mouseEvents.begin());
            keyboardEvents.erase(keyboardEvents.begin());
            gamepadEvents.erase(gamepadEvents.begin());
        }
    }

    static void drawEventsPlot() {
        if (ImPlot::BeginPlot("Input events history", ImVec2(-1, 200), ImPlotFlags_NoMouseText))
        {
            const float time = static_cast<float>(ImGui::GetTime());

            ImPlot::SetupAxes("Time (s)", "Events");

            ImPlot::SetupAxisLimits(ImAxis_X1, time - 30.0, time, ImGuiCond_Always);

            int max = *std::max_element(totalEvents.begin(), totalEvents.end()) + 2;
            ImPlot::SetupAxisLimits(ImAxis_Y1, 0, max, ImGuiCond_Always);

            ImPlot::PlotLine("Total", eventTimes.data(), totalEvents.data(), static_cast<int>(totalEvents.size()));
            ImPlot::PlotLine("Mouse", eventTimes.data(), mouseEvents.data(), static_cast<int>(mouseEvents.size()));
            ImPlot::PlotLine("Keyboard", eventTimes.data(), keyboardEvents.data(), static_cast<int>(keyboardEvents.size()));
            ImPlot::PlotLine("Gamepad", eventTimes.data(), gamepadEvents.data(), static_cast<int>(gamepadEvents.size()));

            ImPlot::EndPlot();
        }
    }

    InputInfo ConfigurationWindow::getInputInfo()
    {
        InputInfo info = InputInfo();

        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;

        // Mouse info
        char mPosBuf[32];
        std::snprintf(mPosBuf, sizeof(mPosBuf), "x: %.0f, y: %.0f", io.MousePos.x, io.MousePos.y);
        info.mousePosition = mPosBuf;

        char mDeltaBuf[32];
        std::snprintf(mDeltaBuf, sizeof(mDeltaBuf), "x: %.0f, y: %.0f", io.MouseDelta.x, io.MouseDelta.y);
        info.mouseDelta = mDeltaBuf;

        char mWheelBuf[32];
        std::snprintf(mWheelBuf, sizeof(mWheelBuf), "%.1f", io.MouseWheel);
        info.mouseWheelDelta = mWheelBuf;

        info.leftMouseButton = io.MouseDown[0] ? "Pressed" : "Released";
        info.rightMouseButton = io.MouseDown[1] ? "Pressed" : "Released";
        info.middleMouseButton = io.MouseDown[2] ? "Pressed" : "Released";
        info.mouseInsideWindow = io.WantCaptureMouse ? "Yes" : "No";

        // Keyboard info
        std::vector<std::string> keysDown;
        std::vector<std::string> keysPressed;
        std::vector<std::string> keysReleased;

        std::vector<std::string> gamePadPressed;

        int mouseEvents = 0;
        int keyboardEvents = 0;
        int gamepadEvents = 0;

        for (ImGuiKey key = ImGuiKey_NamedKey_BEGIN; key < ImGuiKey_NamedKey_END; key = (ImGuiKey)(key + 1))
        {
            // Mouse
            if (key >= ImGuiKey_MouseLeft /*Mouse start*/ &&
                key <= ImGuiKey_MouseWheelY /*Mouse end*/) {
                if (ImGui::IsKeyPressed(key, false) || ImGui::IsKeyReleased(key)) mouseEvents++;
                continue;
            }

            // Gamepad
            if (key >= ImGuiKey_GamepadStart /*Gamepad start*/ &&
                key <= ImGuiKey_GamepadRStickDown /*Gamepad end*/) {
                if (ImGui::IsKeyPressed(key, false) || ImGui::IsKeyReleased(key)) gamepadEvents++;
                if (ImGui::IsKeyPressed(key)) gamePadPressed.push_back(ImGui::GetKeyName(key));
                continue;
            }

            // Keyboard
            if (ImGui::IsKeyPressed(key, false) || ImGui::IsKeyReleased(key)) keyboardEvents++;

            if (ImGui::IsKeyDown(key)) keysDown.push_back(ImGui::GetKeyName(key));
            if (ImGui::IsKeyPressed(key)) {
                std::string kName = ImGui::GetKeyName(key);
                lastKey = ImGui::GetKeyName(key);
                keysPressed.push_back(lastKey);
            }
            if (ImGui::IsKeyReleased(key)) keysReleased.push_back(ImGui::GetKeyName(key));
        }
        info.lastKey = lastKey;
        info.keysDown = std::to_string(keysDown.size());
        info.keysPressed = std::to_string(keysPressed.size());
        info.keysReleased = std::to_string(keysReleased.size());

        info.modShift = io.KeyShift ? "Yes" : "No";
        info.modCtrl = io.KeyCtrl ? "Yes" : "No";
        info.modAlt = io.KeyAlt ? "Yes" : "No";
        info.modSuper = io.KeySuper ? "Yes" : "No";

        info.modCapsLock = (GetKeyState(VK_CAPITAL) & 1) != 0 ? "ON" : "OFF";
        info.modNumLock = (GetKeyState(VK_NUMLOCK) & 1) != 0 ? "ON" : "OFF";

        std::string keysDownList = "";
        for (std::string key : keysDown) keysDownList += "[" + key + "] ";
        info.keysPressedList = keysDownList;

        // Gamepad info
        TryOpenFirstController();
        info.gamepadConnectedB = (gamePad != nullptr) && SDL_GamepadConnected(gamePad);
        //info.gamepadConnectedB = (ImGui::GetIO().BackendFlags & ImGuiBackendFlags_HasGamepad) != 0;
        info.gamePadConnected = info.gamepadConnectedB ? "Yes" : "No";
        if (info.gamepadConnectedB) {
            info.gamePadName = SDL_GetGamepadName(gamePad);

            char buf[64];
            ImVec2 leftStick(
                NormalizeAxis(SDL_GetGamepadAxis(gamePad, SDL_GAMEPAD_AXIS_LEFTX)),
                NormalizeAxis(SDL_GetGamepadAxis(gamePad, SDL_GAMEPAD_AXIS_LEFTY)));
            ImVec2 rightStick(
                NormalizeAxis(SDL_GetGamepadAxis(gamePad, SDL_GAMEPAD_AXIS_RIGHTX)),
                NormalizeAxis(SDL_GetGamepadAxis(gamePad, SDL_GAMEPAD_AXIS_RIGHTY)));

            snprintf(buf, sizeof(buf), "(%.3f, %.3f)", leftStick.x, leftStick.y);
            info.gamePadLeftStickDelta = buf;
            snprintf(buf, sizeof(buf), "(%.3f, %.3f)", rightStick.x, rightStick.y);
            info.gamePadRightStickDelta = buf;

            std::string gamePadList = "";
            for (std::string key : gamePadPressed) gamePadList += "[" + key + "] ";
            info.gamePadButtonsPressedList = gamePadList;
        }

        info.eventsThisFrame = std::to_string(mouseEvents + keyboardEvents + gamepadEvents);
        info.mouseEvents = std::to_string(mouseEvents);
        info.keyboardEvents = std::to_string(keyboardEvents);
        info.gamePadEvents = std::to_string(gamepadEvents);

        updateEventHistory(ImGui::GetTime(), mouseEvents, keyboardEvents, gamepadEvents);

        return info;
    }

    static ImPlotColormap chartsColormap = -1;

    static void initChartsColormap()
    {
        if (chartsColormap == -1)
        {
            const ImVec4 colors[] = {
                ImVec4(0.78f, 0.48f, 0.48f, 1.0f), // Usage (RED)
                ImVec4(0.48f, 0.70f, 0.55f, 1.0f), // Available (GREEN)
                ImVec4(0.78f, 0.63f, 0.42f, 1.0f)  // Reserved (ORANGE)
            };

            chartsColormap = ImPlot::AddColormap("VRAM", colors, IM_ARRAYSIZE(colors), false);
        }
    }

    static void drawCpuPieChart(float cpuUsagePercentage) {
        float freeCpu = 100 - cpuUsagePercentage;

        const char* labels[] = { "Usage", "Free" };
        const float data[] = { cpuUsagePercentage, freeCpu };

        if (ImPlot::BeginPlot("CPU usage", ImVec2(ImGui::GetTextLineHeight() * 32, 200), ImPlotFlags_Equal | ImPlotFlags_NoMouseText))
        {
            ImPlot::SetupAxes(nullptr, nullptr, ImPlotAxisFlags_NoDecorations | ImPlotAxisFlags_NoGridLines, ImPlotAxisFlags_NoDecorations | ImPlotAxisFlags_NoGridLines);

            ImPlot::SetupAxesLimits(0, 1, 0, 1);

            ImPlot::PlotPieChart(labels, data, 2, 0.5f, 0.5f, 0.2f, "%.1f %%", 0);

            ImPlot::EndPlot();
        }
    }

    static void drawRamPieChart(uint64_t totalRamAvailable, uint64_t ramUsage) {
        uint64_t freeRam = totalRamAvailable - ramUsage;

        const char* labels[] = { "Usage", "Free" };
        const float data[] = { (float)ramUsage / totalRamAvailable * 100.f, (float)freeRam / totalRamAvailable * 100.f };

        if (ImPlot::BeginPlot("RAM usage", ImVec2(ImGui::GetTextLineHeight() * 32, 200), ImPlotFlags_Equal | ImPlotFlags_NoMouseText))
        {
            ImPlot::SetupAxes(nullptr, nullptr, ImPlotAxisFlags_NoDecorations | ImPlotAxisFlags_NoGridLines, ImPlotAxisFlags_NoDecorations | ImPlotAxisFlags_NoGridLines);

            ImPlot::SetupAxesLimits(0, 1, 0, 1);

            ImPlot::PlotPieChart(labels, data, 2, 0.5f, 0.5f, 0.2f, "%.1f %%", 0);

            ImPlot::EndPlot();
        }
    }

    static void drawCpuPlot() {
        if (ImPlot::BeginPlot("CPU usage history", ImVec2(ImGui::GetTextLineHeight() * 32, 200), ImPlotFlags_NoMouseText))
        {
            const float time = static_cast<float>(ImGui::GetTime());

            ImPlot::SetupAxes("Time (s)", "CPU usage");

            ImPlot::SetupAxisLimits(ImAxis_X1, time - 30.0, time, ImGuiCond_Always);

            ImPlot::SetupAxisLimits(ImAxis_Y1, 0, 100, ImGuiCond_Always);

            ImPlot::PlotLine("Usage", cpuTimes.data(), cpuUsages.data(), static_cast<int>(cpuUsages.size()), ImPlotLineFlags_Shaded);

            ImPlot::EndPlot();
        }
    }

    static void drawRamPlot(uint64_t totalRamAvailable) {
        if (ImPlot::BeginPlot("RAM usage history", ImVec2(ImGui::GetTextLineHeight() * 32, 200), ImPlotFlags_NoMouseText))
        {
            const float time = static_cast<float>(ImGui::GetTime());

            ImPlot::SetupAxes("Time (s)", "RAM usage");

            ImPlot::SetupAxisLimits(ImAxis_X1, time - 30.0, time, ImGuiCond_Always);

            ImPlot::SetupAxisLimits(ImAxis_Y1, 0, totalRamAvailable, ImGuiCond_Always);

            ImPlot::PlotLine("Usage", cpuTimes.data(), ramUsages.data(), static_cast<int>(ramUsages.size()), ImPlotLineFlags_Shaded);

            ImPlot::EndPlot();
        }
    }

    static void drawVRAMPieChart(uint64_t vramBudget, uint64_t vramUsage, uint64_t vramAvailable, uint64_t vramReserved) {
        const char* labels[] = { "Usage", "Available", "Reserved" };
        const float data[] = { vramUsage / (1024.0 * 1024.0), vramAvailable / (1024.0 * 1024.0), vramReserved / (1024.0 * 1024.0) };

        if (ImPlot::BeginPlot("VRAM Snapshot", ImVec2(ImGui::GetTextLineHeight() * 32, 200), ImPlotFlags_Equal | ImPlotFlags_NoMouseText))
        {
            ImPlot::SetupAxes(nullptr, nullptr, ImPlotAxisFlags_NoDecorations | ImPlotAxisFlags_NoGridLines, ImPlotAxisFlags_NoDecorations | ImPlotAxisFlags_NoGridLines);

            ImPlot::SetupAxesLimits(0, 1, 0, 1);

            ImPlot::PlotPieChart(labels, data, 3, 0.5f, 0.5f, 0.2f, "%.1f Mb", 0);

            ImPlot::EndPlot();
        }
    }

    static std::vector<float> vramTimes;
    static std::vector<float> vramUsageHistory;

    static void updateVRAMHistory(float time, float usageMB)
    {
        constexpr size_t MaxSamples = 8000;

        vramTimes.push_back(time);
        vramUsageHistory.push_back(usageMB);

        if (vramTimes.size() > MaxSamples) {
            vramTimes.erase(vramTimes.begin());
            vramUsageHistory.erase(vramUsageHistory.begin());
        }
    }

    static void drawVRAMPlot(uint64_t vramBudget, uint64_t vramUsage) {

        updateVRAMHistory(ImGui::GetTime(), vramUsage / (1024.0 * 1024.0));

        if (ImPlot::BeginPlot("VRAM usage history", ImVec2(-1, 200), ImPlotFlags_NoMouseText))
        {
            const float time = static_cast<float>(ImGui::GetTime());

            ImPlot::SetupAxes("Time (s)", "Usage (MB)");

            ImPlot::SetupAxisLimits(ImAxis_X1, time - 30.0, time, ImGuiCond_Always);

            ImPlot::SetupAxisLimits(ImAxis_Y1, 0, vramBudget / (1024.0 * 1024.0), ImGuiCond_Always);

            ImPlot::PlotLine("Usage", vramTimes.data(), vramUsageHistory.data(), static_cast<int>(vramTimes.size()), ImPlotLineFlags_Shaded);

            ImPlot::EndPlot();
        }
    }

    // Draws the hardware tab with CPU, RAM, Caps, GPU and VRAM information.
    void ConfigurationWindow::drawHardwareTab()
    {
        if (ImGui::TreeNodeEx("Hardware", ImGuiTreeNodeFlags_Framed)) {
            HardwareInfo info = getHardwareInfo();

            ImGui::Separator();

            drawSpec("CPUs", info.cpus.c_str());
            drawSpec("CPU usage", info.cpuUsagePercentageStr.c_str());
            drawSpec("System RAM", info.ram.c_str());
            drawSpec("RAM usage", info.ramUsageStr.c_str());
            drawSpec("Caps", info.caps.c_str(), true);

            ImGui::Separator();

            initChartsColormap();

            ImPlot::PushColormap(chartsColormap);

            drawCpuPieChart(info.cpuUsagePercentage);
            ImGui::SameLine();
            drawRamPieChart(info.totalRamAvailable, info.ramUsage);

            drawCpuPlot();
            ImGui::SameLine();
            drawRamPlot(info.totalRamAvailable);

            ImGui::Separator();

            drawSpec("GPU", info.gpu.c_str());
            drawSpec("Brand", info.brand.c_str());
            drawSpec("VRAM Budget", info.vramBudget.c_str());
            drawSpec("VRAM Usage", info.vramUsage.c_str());
            drawSpec("VRAM Available", info.vramAvailable.c_str());
            drawSpec("VRAM Reserved", info.vramReserved.c_str());

            ImGui::Separator();

            drawVRAMPieChart(info.vramBudgetBytes, info.vramUsageBytes, info.vramAvailableBytes, info.vramReservedBytes);
            ImGui::SameLine();
            drawVRAMPlot(info.vramBudgetBytes, info.vramUsageBytes);

            ImPlot::PopColormap();

            ImGui::TreePop();
        }
    }

    // Dinamically draws a hardware specification line with a label and value, optionally wrapping the value text.
    void ConfigurationWindow::drawSpec(const char* label, const char* value, bool wrap) {
        std::string finalLabel(label);
        finalLabel.append(":");

        ImGui::Text(finalLabel.c_str());
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, specsColor);
        if (wrap) ImGui::TextWrapped("%s", value);
        else ImGui::TextUnformatted(value);
        ImGui::PopStyleColor();
    }

    void ConfigurationWindow::drawInputTab()
    {
        if (ImGui::TreeNodeEx("Input", ImGuiTreeNodeFlags_Framed)) {
            InputInfo info = getInputInfo();

            ImGui::Separator();
            ImGui::Spacing();

            std::string imguiVersion = "ImGui ";
            imguiVersion.append(ImGui::GetVersion());
            drawSpec("Input system", imguiVersion.c_str());

            ImGui::Spacing();
            ImGui::Spacing();

            ImGui::Text("Mouse");
            ImGui::Separator();
            drawSpec("Mouse position", info.mousePosition.c_str());
            drawSpec("Mouse delta", info.mouseDelta.c_str());
            drawSpec("Mouse wheel delta", info.mouseWheelDelta.c_str());
            drawSpec("Left button pressed", info.leftMouseButton.c_str());
            drawSpec("Right button pressed", info.rightMouseButton.c_str());
            drawSpec("Middle button pressed", info.middleMouseButton.c_str());
            drawSpec("Mouse inside window", info.mouseInsideWindow.c_str());

            ImGui::Spacing();
            ImGui::Spacing();

            ImGui::Text("Keyboard");
            ImGui::Separator();
            drawSpec("Last key pressed", info.lastKey.c_str());
            drawSpec("Keys down", info.keysDown.c_str());
            ImGui::SameLine();
            drawSpec("Keys pressed", info.keysPressed.c_str());
            ImGui::SameLine();
            drawSpec("Keys released", info.keysReleased.c_str());

            ImGui::Spacing();

            ImGui::Text("Control keys");
            drawSpec("Shift pressed", info.modShift.c_str());
            ImGui::SameLine();
            drawSpec("Ctrl pressed", info.modCtrl.c_str());
            ImGui::SameLine();
            drawSpec("Alt pressed", info.modAlt.c_str());

            drawSpec("Super pressed", info.modSuper.c_str());
            ImGui::SameLine();
            drawSpec("Caps lock", info.modCapsLock.c_str());
            ImGui::SameLine();
            drawSpec("Num lock", info.modNumLock.c_str());

            ImGui::Spacing();

            drawSpec("Keys pressed", info.keysPressedList.c_str(), true);

            ImGui::Spacing();
            ImGui::Spacing();

            ImGui::Text("Gamepad");
            ImGui::Separator();
            drawSpec("Gamepad connected", info.gamePadConnected.c_str());
            if (info.gamepadConnectedB) {
                drawSpec("Gamepad name", info.gamePadName.c_str());
                drawSpec("Left stick", info.gamePadLeftStickDelta.c_str());
                drawSpec("Right stick", info.gamePadRightStickDelta.c_str());
                drawSpec("Buttons pressed", info.gamePadButtonsPressedList.c_str(), true);
            }

            ImGui::Spacing();
            ImGui::Spacing();

            ImGui::Text("Statistics");
            ImGui::Separator();
            drawSpec("Events this frame", info.eventsThisFrame.c_str());
            drawSpec("Mouse events", info.mouseEvents.c_str());
            ImGui::SameLine();
            drawSpec("Keyboard events", info.keyboardEvents.c_str());
            ImGui::SameLine();
            drawSpec("Gamepad events", info.gamePadEvents.c_str());

            ImGui::Spacing();
            drawEventsPlot();

            ImGui::TreePop();
        }
    }

    // Auto-registration of the ConfigurationWindow in the WindowRegistry
    namespace
    {
        bool registered = WindowRegistry::Register([]() -> std::unique_ptr<WindowsManager> { return std::make_unique<ConfigurationWindow>(); });
    }
}