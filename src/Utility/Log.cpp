#include "Log.h"
#include <iostream>
#include <cstdarg>
#include <cstdio>
#include <string>

void Log(const char file[], int line, const char* format, ...)
{
    static char tmpString1[4096];
    static va_list ap;

    const char* fileName = strrchr(file, '/');

    if(fileName == nullptr) fileName = strrchr(file, '\\');
    if (fileName != nullptr) fileName++;
    else fileName = file;

    // Construct the string from variable arguments
    va_start(ap, format);
    vsnprintf(tmpString1, 4096, format, ap);
    va_end(ap);

    // Construct the final log message
    std::string logMessage = std::string() + fileName + "(" + std::to_string(line) + ") : " + tmpString1 + "\n";

    // Print the formatted string to the standard error stream
    std::cerr << logMessage << std::endl;
}