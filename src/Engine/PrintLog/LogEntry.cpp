#include "LogEntry.h"
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace Engine
{
    LogEntry::LogEntry(std::string text, LogLevel level) : text(text), level(level) {
        timeStr = getTimestamp();
    }

    std::string LogEntry::print() const {
        std::string levelStr;
        switch (level) {
        case LogLevel::WARNING:
            levelStr = "WAR";
            break;
        case LogLevel::ERRORS:
            levelStr = "ERR";
            break;
        default:
            levelStr = "LOG";
            break;
        }
        return "[" + timeStr + "] " + levelStr + ": " + text;
    }

    std::string LogEntry::getTimestamp()
    {
        using namespace std::chrono;

        auto now = system_clock::now();
        auto time = system_clock::to_time_t(now);

        auto ms = duration_cast<milliseconds>(now.time_since_epoch()) % 1000;

        std::tm tm{};

#ifdef _WIN32
        localtime_s(&tm, &time);
#else
        localtime_r(&time, &tm);
#endif

        std::ostringstream oss;
        oss << std::put_time(&tm, "%H:%M:%S")
            << '.' << std::setfill('0') << std::setw(3) << ms.count();

        return oss.str();
    }
}