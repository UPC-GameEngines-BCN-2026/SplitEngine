#pragma once

#include <iostream>
#include <string>
#include "LogLevel.h"

namespace Engine
{
    struct LogEntry {
    public:
        LogEntry(std::string text, LogLevel level);
        std::string print() const; // Returns a formatted version of the message, e.g. "[2026/09/22 23:48] LOG: OpenGL successfully loaded", "[2026/09/22 23:48] WAR: OpenGL version is outdated" or "[2026/09/22 23:48] ERR: OpenGL could not be loaded"

        std::string text;
        LogLevel level;
        std::string timeStr;

    private:
        std::string getTimestamp();
    };
}