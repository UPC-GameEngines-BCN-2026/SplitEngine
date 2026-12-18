#pragma once

namespace Engine
{
    enum LogLevel {
        INFO,    // white  -> information messages and debugging logs
        WARNING, // yellow -> important messages and low impact errors
        ERRORS    // red    -> high impact and critical errors
    };
}