#include "Log.h"

#include <iostream>
#include <string>
#include <cstdio>
#include <cstring>

namespace Engine
{
    namespace
    {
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

    namespace { LogSink sink; }

    void SetLogSink(LogSink s) { sink = std::move(s); }

    void LogImproved(int level, const char file[], int line, const std::string& text)
    {
        std::string message = GetFileName(file) + "(" + std::to_string(line) + "): " + text;

        if (sink) sink(level, message);

        switch (level)
        {
        case 0: std::cout << message << std::endl; break;
        case 1: std::cout << "[WARNING] " << message << std::endl; break;
        case 2: std::cout << "[ERROR] " << message << std::endl; break;
        }
    }
}