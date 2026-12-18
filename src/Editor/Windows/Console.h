#pragma once

#include <iostream>
#include <vector>
#include <mutex>
#include <atomic>
#include "imgui.h"
#include "PrintLog/LogEntry.h"
#include "WindowsManager.h"

namespace Editor
{
    using namespace Engine;

    class Console : public WindowsManager
    {
    public:
        Console();

        void DrawWindow() override;

        void printInfo(std::string text);
        void printWarning(std::string text);
        void printError(std::string text);
        void clearConsole();

    private:
        void addLog(LogEntry log);
        void ShowWindow();
        void copyLogs();
        void invalidateCache();
        const std::vector<LogEntry>& getFilteredLogs();
        std::string logsToString(const std::vector<LogEntry>& logs);

        bool autoScroll = true;
        bool showInfo = true;
        bool showWarnings = true;
        bool showErrors = true;
        char textFilter[256] = "";
        std::vector<LogEntry> logs;

        std::atomic<bool> reloadCache{ true };
        std::mutex logMutex;
        std::vector<LogEntry> filteredLogsCache;

        int infoLogCount = 0;
        int warningLogCount = 0;
        int errorLogCount = 0;

        const ImVec4 infoColor = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
        const ImVec4 warningColor = ImVec4(1.0f, 0.85f, 0.3f, 1.0f);
        const ImVec4 errorColor = ImVec4(1.0f, 0.35f, 0.35f, 1.0f);
    };
}