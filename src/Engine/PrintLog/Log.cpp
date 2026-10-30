#include "Log.h"
/*Engine should not include Editor classes*/ #include "../Editor/Windows/Console.h"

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

void LogImproved(int level, const char file[], int line, const std::string& text)
{
    std::string message = GetFileName(file) + "(" + std::to_string(line) + "): " + text;

    switch (level)
    {
    case 0:
        if (console) console->printInfo(message);
        std::cout << message << std::endl;
        break;

    case 1:
        if (console) console->printWarning(message);
        std::cout << "[WARNING] " << message << std::endl;
        break;

    case 2:
        if (console) console->printError(message);
        std::cout << "[ERROR] " << message << std::endl;
        break;
    default: break;
    }
}

//void Log(const char file[], int line, const char* format, ...)
//{
//    va_list args;
//    va_start(args, format);
//
//    std::string message = FormatMessage(file, line, format, args);
//
//    va_end(args);
//
//    // Print to the engine console.
//    if (console != nullptr) console->printInfo(message);
//
//    // Print to the standard error output.
//    std::cout << message << std::endl;
//}
//
//void LogWarning(const char file[], int line, const char* format, ...)
//{
//    va_list args;
//    va_start(args, format);
//
//    std::string message = FormatMessage(file, line, format, args);
//
//    va_end(args);
//
//    // Print to the engine console.
//    if (console != nullptr) console->printWarning(message);
//
//    // Print to the standard error output.
//    std::cout << "[WARNING] " << message << std::endl;
//}
//
//void LogError(const char file[], int line, const char* format, ...)
//{
//    va_list args;
//    va_start(args, format);
//
//    std::string message = FormatMessage(file, line, format, args);
//
//    va_end(args);
//
//    // Print to the engine console.
//	if (console != nullptr) console->printError(message);
//
//    // Print to the standard error output.
//    std::cout << "[ERROR] " << message << std::endl;
//}