#pragma once

#include <iostream>
#include <vector>
#include "imgui.h"
#include "LogEntry.h"
#include "Windows/WindowsManager.h"

class Console : WindowsManager {

    public:
        Console();
        void printInfo(std::string text);
        void printWarning(std::string text);
        void printError(std::string text);
        void clearConsole();
        void DrawWindow() override;
    
    private:
        void addLog(LogEntry log);
        void ShowWindow();
        void copyLogs();
        void invalidateCache();
        const std::vector<const LogEntry*>& getFilteredLogs();
        std::string logsToString(const std::vector<const LogEntry*>& logs);
    
        bool autoScroll = true;
        bool showInfo = true;
        bool showWarnings = true;
        bool showErrors = true;
        char textFilter[256] = "";
        std::vector<LogEntry> logs;

        bool reloadCache = true;
        std::vector<const LogEntry*> filteredLogsCache;

        int infoLogCount = 0;
        int warningLogCount = 0;
        int errorLogCount = 0;

        const ImVec4 infoColor = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
        const ImVec4 warningColor = ImVec4(1.0f, 0.85f, 0.3f, 1.0f);
        const ImVec4 errorColor = ImVec4(1.0f, 0.35f, 0.35f, 1.0f);

    public:
        bool showWindow = true;
};