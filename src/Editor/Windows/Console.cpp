#include "Console.h"
#include "WindowRegistry.h"

#include <algorithm>

namespace Editor
{
    Console::Console() {
        this->name = "Console";

        autoScroll = true;
        showInfo = true;
        showWarnings = true;
        showErrors = true;
        logs = std::vector<LogEntry>();
        reloadCache = true;
    }

    void Console::printInfo(std::string text) {
        addLog(LogEntry(text.substr(0, 9999), LogLevel::INFO));
    }

    void Console::printWarning(std::string text) {
        addLog(LogEntry(text.substr(0, 9999), LogLevel::WARNING));
    }

    void Console::printError(std::string text) {
        addLog(LogEntry(text.substr(0, 9999), LogLevel::ERRORS));
    }

    void Console::clearConsole() {
        std::lock_guard<std::mutex> lock(logMutex);
        logs.clear();
        reloadCache = true;
    }

    void Console::DrawWindow() {

        if (!showWindow) return;
        if (!ImGui::Begin("Console")) {
            ImGui::End();
            return;
        }
        ShowWindow();
        ImGui::End();
    }

    void Console::addLog(LogEntry log) {
        std::lock_guard<std::mutex> lock(logMutex);
        logs.push_back(std::move(log));
        reloadCache = true;
    }

    void Console::ShowWindow() {
        // Toolbar
        if (ImGui::Button("Clear")) clearConsole();
        ImGui::SameLine();
        if (ImGui::Button("Copy")) copyLogs();
        ImGui::SameLine();
        ImGui::Checkbox("Auto-scroll", &autoScroll);

        std::string infoLbl = "Info(" + std::to_string(infoLogCount) + ")";
        std::string warningLbl = "Warnings(" + std::to_string(warningLogCount) + ")";
        std::string errorLbl = "Errors(" + std::to_string(errorLogCount) + ")";

        ImGuiStyle& style = ImGui::GetStyle();
        ImVec4 defCheckboxColor = style.Colors[ImGuiCol_CheckMark];
        ImVec4 defTextColor = style.Colors[ImGuiCol_Text];

        ImGui::SameLine();
        style.Colors[ImGuiCol_CheckMark] = infoColor;
        style.Colors[ImGuiCol_Text] = infoColor;
        if (ImGui::Checkbox(infoLbl.c_str(), &showInfo)) invalidateCache();
        ImGui::SameLine();
        style.Colors[ImGuiCol_CheckMark] = warningColor;
        style.Colors[ImGuiCol_Text] = warningColor;
        if (ImGui::Checkbox(warningLbl.c_str(), &showWarnings)) invalidateCache();
        ImGui::SameLine();
        style.Colors[ImGuiCol_CheckMark] = errorColor;
        style.Colors[ImGuiCol_Text] = errorColor;
        if (ImGui::Checkbox(errorLbl.c_str(), &showErrors)) invalidateCache();

        style.Colors[ImGuiCol_CheckMark] = defCheckboxColor;
        style.Colors[ImGuiCol_Text] = defTextColor;

        ImGui::SetNextItemWidth(400);
        if (ImGui::InputText("Filter", textFilter, IM_ARRAYSIZE(textFilter))) invalidateCache();
        ImGui::Separator();

        // Scrolling log area
        ImGui::BeginChild("ScrollRegion", ImVec2(0, 0), false, ImGuiWindowFlags_HorizontalScrollbar);

        for (auto& log : getFilteredLogs()) {
            ImVec4 color;
            bool hasColor = true;
            switch (log.level) {
            case LogLevel::WARNING: color = warningColor; break;
            case LogLevel::ERRORS:  color = errorColor; break;
            default: hasColor = false; break; // INFO stays default (white) text
            }
            if (hasColor) ImGui::PushStyleColor(ImGuiCol_Text, color);
            ImGui::TextUnformatted(log.print().c_str());
            if (hasColor) ImGui::PopStyleColor();
        }

        if (autoScroll && ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
            ImGui::SetScrollHereY(1.0f);

        ImGui::EndChild();
    }

    void Console::copyLogs() {
        ImGui::SetClipboardText(logsToString(getFilteredLogs()).c_str());
    }

    void Console::invalidateCache() {
        reloadCache = true;
    }

    const std::vector<LogEntry>& Console::getFilteredLogs() {
        if (!reloadCache)
            return filteredLogsCache;

        std::lock_guard<std::mutex> lock(logMutex);
        filteredLogsCache.clear();
        infoLogCount = 0;
        warningLogCount = 0;
        errorLogCount = 0;

        std::string lowerFilter = textFilter;
        std::transform(lowerFilter.begin(), lowerFilter.end(), lowerFilter.begin(), [](unsigned char c) { return std::tolower(c); });

        for (const auto& log : logs) {
            std::string lowerText = log.text;
            std::transform(lowerText.begin(), lowerText.end(), lowerText.begin(), [](unsigned char c) { return std::tolower(c); });

            bool matchesFilter = true;
            if (textFilter[0] != '\0' && lowerText.find(lowerFilter) == std::string::npos) matchesFilter = false;

            switch (log.level) {
            case LogLevel::INFO:
                ++infoLogCount;
                if (showInfo && matchesFilter) filteredLogsCache.push_back(log);
                break;
            case LogLevel::WARNING:
                ++warningLogCount;
                if (showWarnings && matchesFilter) filteredLogsCache.push_back(log);
                break;
            case LogLevel::ERRORS:
                ++errorLogCount;
                if (showErrors && matchesFilter) filteredLogsCache.push_back(log);
                break;
            }
        }
        reloadCache = false;
        return filteredLogsCache;
    }

    std::string Console::logsToString(const std::vector<LogEntry>& logs) {
        std::string logsStr = "";
        for (auto& log : logs) logsStr += log.print() + "\n";
        return logsStr;
    }

    // Auto-registration of the Console in the WindowRegistry
    namespace
    {
        bool registered = WindowRegistry::Register([]() -> std::unique_ptr<WindowsManager> { return std::make_unique<Console>(); });
    }
}