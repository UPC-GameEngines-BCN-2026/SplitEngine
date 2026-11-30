#pragma once
#include <cstdint>
#include <memory>
#include <string>

#include "Module.h"
#include <Components/ScriptComponent.h>

extern "C" {
    typedef struct _MonoDomain   MonoDomain;
    typedef struct _MonoAssembly MonoAssembly;
    typedef struct _MonoImage    MonoImage;
    typedef struct _MonoObject   MonoObject;
    typedef struct _MonoMethod   MonoMethod;
}

class ScriptInstance
{
public:
    ScriptInstance(MonoObject* object, MonoMethod* awake, MonoMethod* start, MonoMethod* update, MonoMethod* postUpdate);
    ~ScriptInstance();

    ScriptInstance(const ScriptInstance&) = delete;
    ScriptInstance& operator=(const ScriptInstance&) = delete;

    void Awake();
    void Start();
    void Update();
    void PostUpdate();

private:
    void Invoke(MonoMethod* method) const;

    uint32_t gcHandle = 0;
    MonoMethod* awakeMethod = nullptr;
    MonoMethod* startMethod = nullptr;
    MonoMethod* updateMethod = nullptr;
    MonoMethod* postUpdateMethod = nullptr;
};

class ScriptModule : public Module
{
public:
    ScriptModule() = default;
    ~ScriptModule();

    bool Init() override;

    bool IsInitialized() const { return domain != nullptr; }

    // Create an instance of the class C# indicated.
    std::unique_ptr<ScriptInstance> CreateInstance(const std::string& nameSpace, const std::string& className);

private:
    //std::unique_ptr<ScriptComponent> script;

    MonoDomain* domain      = nullptr;
    MonoAssembly* assembly  = nullptr;
    MonoImage* image        = nullptr;
};