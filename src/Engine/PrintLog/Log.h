#ifndef LOG_H
#define LOG_H

#include <cstdarg>
#include <sstream>
#include <string>

namespace Engine
{
    class Console;

    // Connects the logger with the engine console.
    void SetConsole(Console* console);

    void LogImproved(int level, const char file[], int line, const std::string& text);

    template<typename... Args>
    std::string BuildMessage(const Args&... args)
    {
        std::ostringstream ss;
        (ss << ... << args); // <- This is called fold expresion
        return ss.str();
    }

    template<typename... Args>
    void Log(const char file[], int line, const Args&... args)
    {
        LogImproved(0, file, line, BuildMessage(args...));
    }

    template<typename... Args>
    void LogWarning(const char file[], int line, const Args&... args)
    {
        LogImproved(1, file, line, BuildMessage(args...));
    }

    template<typename... Args>
    void LogError(const char file[], int line, const Args&... args)
    {
        LogImproved(2, file, line, BuildMessage(args...));
    }
}

    // Log levels
    //void Log(const char file[], int line, const char* format, ...);
    //void LogWarning(const char file[], int line, const char* format, ...);
    //void LogError(const char file[], int line, const char* format, ...);

    // Macros automatically add file and line information.
#define LOG(format, ...) \
    Log(__FILE__, __LINE__, format, ##__VA_ARGS__)

#define LOG_WARNING(format, ...) \
    LogWarning(__FILE__, __LINE__, format, ##__VA_ARGS__)

#define LOG_ERROR(format, ...) \
    LogError(__FILE__, __LINE__, format, ##__VA_ARGS__)

#endif