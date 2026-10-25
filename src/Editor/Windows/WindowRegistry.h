#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "WindowsManager.h"

// Make that every window registers itself in this registry, so we can create them dynamically
// so WindowsManagerSystem doesn't need to include all the windows headers, just this one.
class WindowRegistry
{
public:
    // Comento en español porque es muy complicado y me cuesta un poco entender cómo funciona xd
    // Factory representa cualquier función que no recibe argumentos y devuelve un std::unique_ptr<WindowsManager>
    using Factory = std::function<std::unique_ptr<WindowsManager>()>;

    static std::vector<Factory>& GetFactories()
    {
		// Se utiliza una variable estática dentro de la función para almacenar las fábricas registradas.
        static std::vector<Factory> factories;
        return factories;
    }

	// Return true only to allow static registration in the window class
    static bool Register(Factory factory)
    {
		// std::move (factory) es necesario para evitar copias innecesarias de la función lambda, 
        // ya que std::function no tiene un constructor de movimiento explícito. 
        // Esto permite que la función lambda se mueva en lugar de copiarse, 
        // lo que es más eficiente en términos de rendimiento y uso de memoria.
        GetFactories().push_back(std::move(factory));
        return true;
    }
};