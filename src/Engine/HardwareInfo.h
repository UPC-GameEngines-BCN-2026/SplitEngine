#pragma once

#include <string>

namespace Engine
{
    struct HardwareInfo {
        std::string cpus = "";
        std::string ram = "";
        std::string caps = "";
        std::string gpu = "";
        std::string brand = "";
        std::string vramBudget = "";
        std::string vramUsage = "";
        std::string vramAvailable = "";
        std::string vramReserved = "";
        uint64_t vramBudgetBytes = 0;
        uint64_t vramUsageBytes = 0;
        uint64_t vramAvailableBytes = 0;
        uint64_t vramReservedBytes = 0;
        std::string cpuUsagePercentageStr = "";
        std::string totalRamAvailableStr = "";
        std::string ramUsageStr = "";
        float cpuUsagePercentage = 0.f;
        uint64_t totalRamAvailable = 0;
        uint64_t ramUsage = 0;
    };
}