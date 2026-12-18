#pragma once

#include <string>
#include <map>
#include <unordered_map>
#include <functional>
#include "GameObject/GameObject.h"
#include "Component/Component.h"
#include <PrintLog/Log.h>

namespace Engine
{
    using namespace Editor;

    using ComponentFactory = std::function<std::shared_ptr<Component>(std::shared_ptr<GameObject>)>;

    class ComponentRegistry
    {
    public:
        struct ComponentSerializer
        {
            std::function<json(const Component&)> save;
            std::function<void(GameObject&, const json&)> load;
            std::function<void(Component&, const json&)> apply;
        };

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
            types[name] = ::GetTypeId<T>();

            // Change true for something that makes sure that from_json and to_json are created in the component
            if constexpr (true)
            {
                ComponentSerializer serializer;
                serializer.save = [](const Component& component) { return json(static_cast<const T&>(component)); };
                serializer.apply = [](Component& component, const json& j) { j.get_to(static_cast<T&>(component)); };
                serializer.load = [](GameObject& gameObject, const json& j)
                    {
                        auto component = std::make_shared<T>();
                        if (j.contains("data")) j["data"].get_to(*component);

                        component->SetID(j["id"]);
                        component->active = j["active"];

                        gameObject.AddComponent<T>(component);
                    };
                serializers[::GetTypeId<T>()] = std::move(serializer);
            }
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
                LOG_ERROR("Component ", name, "not registered");
                return nullptr;
            }

            return it->second(go);
        }

        const ComponentSerializer* GetSerializerByTypeId(const TypeId id) const
        {
            auto it = serializers.find(id);
            return it != serializers.end() ? &it->second : nullptr;
        }

        const ComponentSerializer* GetSerializerByName(const std::string& name) const
        {
            auto it = types.find(name);
            return it != types.end() ? GetSerializerByTypeId(it->second) : nullptr;
        }

        const std::map<std::string, ComponentFactory>& GetEntries() const { return entries; }

    private:
        std::map<std::string, ComponentFactory> entries;
        std::unordered_map<TypeId, std::string> names;
        std::unordered_map<std::string, TypeId> types;
        std::unordered_map<TypeId, ComponentSerializer> serializers;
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
}