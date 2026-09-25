#pragma once

#include <string>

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
};