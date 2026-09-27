#include "ConfigurationWindow.h"
#include "WindowRegistry.h"

#include <glad/glad.h>
#include <SDL3/SDL.h>

#include <string>
#include <cstdio>
#include <cstdint>

#ifdef _WIN32
#include <wrl/client.h>
#include <dxgi1_4.h>
#pragma comment(lib, "dxgi.lib")
using Microsoft::WRL::ComPtr;
#endif

#ifdef __linux__

#endif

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

        ImGui::SliderInt("Max FPS", &targetFrameRate, 0, 144);
        if (targetFrameRate ==0) ImGui::Text("Limit Framerate: None");
        else ImGui::Text("Limit Framerate: %d", targetFrameRate);

        ImGui::Text("Current Framerate %d", currentFPS);
        
       
        char title[25];
        sprintf_s(title, 25, "Framerate%.1f", fps_log[fps_log.size() - 1]);
        ImGui::PlotHistogram("##framerate", &fps_log[0], fps_log.size(), 0, title, 0.0f, 100.0f, ImVec2(310, 100));
        sprintf_s(title, 25, "Milliseconds%.1f", ms_log[fps_log.size() - 1]);
        ImGui::PlotHistogram("##milliseconds", &ms_log[0], ms_log.size(), 0, title, 0.0f, 40.0f, ImVec2(310, 100));

        ImGui::TreePop();
    }
}

void ConfigurationWindow::drawWindowTab()
{
    if (ImGui::TreeNodeEx("Window", ImGuiTreeNodeFlags_Framed)) {
        // CONTENT...
        ImGui::TreePop();
    }
}

// Holds GPU information.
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

#ifdef _WIN32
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
    HardwareInfo info = HardwareInfo();
    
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
    
    GpuInfo gpuInfo;
#ifdef _WIN32
    gpuInfo = getDxgiGpuInfo();
#elif defined(__linux__)
    gpuInfo = getLinuxGpuInfo();
#endif
    
    if (gpuInfo.idsValid) {
        char gpuBuf[64];
        std::snprintf(gpuBuf, sizeof(gpuBuf), "vendor %u device %u", gpuInfo.vendorId, gpuInfo.deviceId);
        info.gpu = gpuBuf;
    }
    if (gpuInfo.memValid) {
        info.vramBudget = bytesToMb(gpuInfo.budgetBytes);
        info.vramUsage = bytesToMb(gpuInfo.usageBytes);
        info.vramAvailable = bytesToMb(gpuInfo.availableBytes);
        info.vramReserved  = bytesToMb(gpuInfo.reservedBytes);

        info.vramBudgetBytes = gpuInfo.budgetBytes;
        info.vramUsageBytes = gpuInfo.usageBytes;
        info.vramAvailableBytes = gpuInfo.availableBytes;
        info.vramReservedBytes = gpuInfo.reservedBytes;
    }
    
    return info;
}

static ImPlotColormap vramColormap = -1;

static void initVRAMColormap()
{
    if (vramColormap == -1)
    {
        const ImVec4 colors[] = {
            ImVec4(0.78f, 0.48f, 0.48f, 1.0f), // Usage (RED)
            ImVec4(0.48f, 0.70f, 0.55f, 1.0f), // Available (GREEN)
			ImVec4(0.78f, 0.63f, 0.42f, 1.0f)  // Reserved (ORANGE)
        };

        vramColormap = ImPlot::AddColormap("VRAM", colors, IM_ARRAYSIZE(colors), false);
    }
}

static void drawVRAMPieChart(uint64_t vramBudget, uint64_t vramUsage, uint64_t vramAvailable, uint64_t vramReserved) {
    const char* labels[] = { "Usage", "Available", "Reserved" };
    const float data[] = { vramUsage / (1024.0 * 1024.0), vramAvailable / (1024.0 * 1024.0), vramReserved / (1024.0 * 1024.0) };

    initVRAMColormap();

    ImPlot::PushColormap(vramColormap);

    if (ImPlot::BeginPlot("VRAM Snapshot", ImVec2(ImGui::GetTextLineHeight() * 32, ImGui::GetTextLineHeight() * 32), ImPlotFlags_Equal | ImPlotFlags_NoMouseText))
    {
        ImPlot::SetupAxes(nullptr, nullptr, ImPlotAxisFlags_NoDecorations | ImPlotAxisFlags_NoGridLines, ImPlotAxisFlags_NoDecorations | ImPlotAxisFlags_NoGridLines);

        ImPlot::SetupAxesLimits(0, 1, 0, 1);

        ImPlot::PlotPieChart(labels, data, 3, 0.5f, 0.5f, 0.4f, "%.1f Mb", 0);

        ImPlot::EndPlot();
    }

    ImPlot::PopColormap();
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

    ImPlot::PushColormap(vramColormap);

    if (ImPlot::BeginPlot("VRAM Usage History", ImVec2(-1, 200), ImPlotFlags_NoMouseText))
    {
        const float time = static_cast<float>(ImGui::GetTime());

        ImPlot::SetupAxes("Time (s)", "Usage (MB)");

        ImPlot::SetupAxisLimits(ImAxis_X1, time - 30.0, time, ImGuiCond_Always);

        ImPlot::SetupAxisLimits(ImAxis_Y1, 0, vramBudget / (1024.0 * 1024.0), ImGuiCond_Always);

        ImPlot::PlotLine("Usage", vramTimes.data(), vramUsageHistory.data(), static_cast<int>(vramTimes.size()), ImPlotLineFlags_Shaded);

        ImPlot::EndPlot();
    }

    ImPlot::PopColormap();
}

// Draws the hardware tab with CPU, RAM, Caps, GPU and VRAM information.
void ConfigurationWindow::drawHardwareTab()
{
    HardwareInfo info = getHardwareInfo();
    
    if (ImGui::TreeNodeEx("Hardware", ImGuiTreeNodeFlags_Framed)) {
        ImGui::Separator();

        drawHardwareSpec("CPUs", info.cpus.c_str());
        drawHardwareSpec("System RAM", info.ram.c_str());
        drawHardwareSpec("Caps", info.caps.c_str(), true);

        ImGui::Separator();

        drawHardwareSpec("GPU", info.gpu.c_str());
        drawHardwareSpec("Brand", info.brand.c_str());
        drawHardwareSpec("VRAM Budget", info.vramBudget.c_str());
        drawHardwareSpec("VRAM Usage", info.vramUsage.c_str());
        drawHardwareSpec("VRAM Available", info.vramAvailable.c_str());
        drawHardwareSpec("VRAM Reserved", info.vramReserved.c_str());

        ImGui::Separator();

        drawVRAMPieChart(info.vramBudgetBytes, info.vramUsageBytes, info.vramAvailableBytes, info.vramReservedBytes);
        ImGui::SameLine();
        drawVRAMPlot(info.vramBudgetBytes, info.vramUsageBytes);

        ImGui::TreePop();
    }
}

// Dinamically draws a hardware specification line with a label and value, optionally wrapping the value text.
void ConfigurationWindow::drawHardwareSpec(const char* label, const char* value, bool wrap) {
    std::string finalLabel(label);
    finalLabel.append(": ");
    
    ImGui::Text(finalLabel.c_str());
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Text, specsColor);
    if (wrap) ImGui::TextWrapped("%s", value);
    else ImGui::TextUnformatted(value);
    ImGui::PopStyleColor();
}

// Auto-registration of the ConfigurationWindow in the WindowRegistry
namespace
{
    bool registered = WindowRegistry::Register([]() -> std::unique_ptr<WindowsManager> { return std::make_unique<ConfigurationWindow>(); });
}