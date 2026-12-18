#ifndef LOG_H
#define LOG_H

#include <cstdarg>
#include <sstream>
#include <string>
#include <functional>

namespace Engine
{
    using LogSink = std::function<void(int level, const std::string& message)>;
    void SetLogSink(LogSink sink);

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

    // Macros automatically add file and line information.
#define LOG(format, ...) \
    ::Engine::Log(__FILE__, __LINE__, format, ##__VA_ARGS__)

#define LOG_WARNING(format, ...) \
    ::Engine::Log(__FILE__, __LINE__, format, ##__VA_ARGS__)

#define LOG_ERROR(format, ...) \
    ::Engine::Log(__FILE__, __LINE__, format, ##__VA_ARGS__)

#endif