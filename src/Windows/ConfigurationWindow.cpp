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
        // CONTENT...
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
    }
    
    return info;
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