#include "Log.h"
#include "Windows/Console.h"

#include <iostream>
#include <string>
#include <cstdio>
#include <cstring>

namespace
{
    Console* console = nullptr;

    std::string GetFileName(const char file[])
    {
        const char* fileName = strrchr(file, '/');

        if (fileName == nullptr) fileName = strrchr(file, '\\');
        if (fileName != nullptr) return std::string(fileName + 1);

        return std::string(file);
    }

    std::string FormatMessage(const char file[], int line, const char* format, va_list args)
    {
        char buffer[4096];

        vsnprintf(buffer, sizeof(buffer), format, args);

        return GetFileName(file) + "(" + std::to_string(line) + ") : " + buffer;
    }
}

void SetConsole(Console* newConsole) { console = newConsole; }

void Log(const char file[], int line, const char* format, ...)
{
    va_list args;
    va_start(args, format);

    std::string message = FormatMessage(file, line, format, args);

    va_end(args);

    // Print to the engine console.
    if (console != nullptr) console->printInfo(message);

    // Print to the standard error output.
    std::cout << message << std::endl;
}

void LogWarning(const char file[], int line, const char* format, ...)
{
    va_list args;
    va_start(args, format);

    std::string message = FormatMessage(file, line, format, args);

    va_end(args);

    // Print to the engine console.
    if (console != nullptr) console->printWarning(message);

    // Print to the standard error output.
    std::cout << "[WARNING] " << message << std::endl;
}

void LogError(const char file[], int line, const char* format, ...)
{
    va_list args;
    va_start(args, format);

    std::string message = FormatMessage(file, line, format, args);

    va_end(args);

    // Print to the engine console.
	if (console != nullptr) console->printError(message);

    // Print to the standard error output.
    std::cout << "[ERROR] " << message << std::endl;
}