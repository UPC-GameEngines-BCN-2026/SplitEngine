#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "WindowsManager.h"

namespace Editor
{
    // Make that every window registers itself in this registry, so we can create them dynamically
    // so WindowsManagerSystem doesn't need to include all the windows headers, just this one.
    class WindowRegistry
    {
    public:
        using Factory = std::function<std::unique_ptr<WindowsManager>()>;

        static std::vector<Factory>& GetFactories()
        {
            static std::vector<Factory> factories;
            return factories;
        }

        // Return true only to allow static registration in the window class
        static bool Register(Factory factory)
        {
            GetFactories().push_back(std::move(factory));
            return true;
        }
    };
}