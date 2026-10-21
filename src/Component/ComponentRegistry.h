#pragma once

#include <string>
#include <map>
#include <unordered_map>
#include <functional>
#include "GameObject/GameObject.h"
#include "Component/Component.h"
#include <PrintLog/Log.h>

class ComponentRegistry
{
public:
    static ComponentRegistry& Get()
    {
        static ComponentRegistry instance;
        return instance;
    }

    template<typename T>
    void Register(const std::string& name)
    {
        entries[name] = [](std::shared_ptr<GameObject> go) { go->AddComponent<T>(); };
        names[::GetTypeId<T>()] = name;
    }

    std::string GetName(const Component* component) const
    {
        if (!component) return "Component";

        auto it = names.find(component->GetType());
        return it != names.end() ? it->second : "Component";
    }

    const std::map<std::string, std::function<void(std::shared_ptr<GameObject>)>>& GetEntries() const { return entries; }

private:
    std::map<std::string, std::function<void(std::shared_ptr<GameObject>)>> entries;
    std::unordered_map<TypeId, std::string> names;
};

template<typename T>
struct ComponentRegistrator
{
    ComponentRegistrator(const std::string& name)
    {
        ComponentRegistry::Get().Register<T>(name);
    }
};

// creates a static variable of Registrator so is can be used directly on global namespace
#define REGISTER_COMPONENT_WITH_NAME(Type, name) static ComponentRegistrator<Type> registrator##Type(#name)

// same as above but it uses the class name as the component name
#define REGISTER_COMPONENT(Type) static ComponentRegistrator<Type> registrator##Type(#Type)