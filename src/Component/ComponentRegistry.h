#pragma once

#include <string>
#include <map>
#include <unordered_map>
#include <functional>
#include "GameObject/GameObject.h"
#include "Component/Component.h"
#include <PrintLog/Log.h>

using ComponentFactory = std::function<std::shared_ptr<Component>(std::shared_ptr<GameObject>)>;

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
        entries[name] = [](std::shared_ptr<GameObject> go) 
            { return std::static_pointer_cast<Component>(go->AddComponent<T>()); };

        names[::GetTypeId<T>()] = name;
    }

    std::string GetName(const Component* component) const
    {
        if (!component) return "Component";

        auto it = names.find(component->GetType());
        return it != names.end() ? it->second : "Component";
    }

    std::shared_ptr<Component> CreateComponent(const std::string& name, std::shared_ptr<GameObject> go) const
    {
        auto it = entries.find(name);
        if (it == entries.end())
        {
            LOG_ERROR("Component ", name , "not registered");
            return nullptr;
        }

        return it->second(go);
    }

    const std::map<std::string, ComponentFactory>& GetEntries() const { return entries; }

private:
    std::map<std::string, ComponentFactory> entries;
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