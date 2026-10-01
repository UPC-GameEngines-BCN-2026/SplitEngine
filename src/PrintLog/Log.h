#ifndef LOG_H
#define LOG_H

#include <cstdarg>

class Console;

// Connects the logger with the engine console.
void SetConsole(Console* console);

// Log levels
void Log(const char file[], int line, const char* format, ...);
void LogWarning(const char file[], int line, const char* format, ...);
void LogError(const char file[], int line, const char* format, ...);

// Macros automatically add file and line information.
#define LOG(format, ...) \
    Log(__FILE__, __LINE__, format, ##__VA_ARGS__)

#define LOG_WARNING(format, ...) \
    LogWarning(__FILE__, __LINE__, format, ##__VA_ARGS__)

#define LOG_ERROR(format, ...) \
    LogError(__FILE__, __LINE__, format, ##__VA_ARGS__)

#endif