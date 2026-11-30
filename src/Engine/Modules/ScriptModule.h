#pragma once
#include <cstdint>
#include <memory>
#include <string>

#include "Module.h"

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
    ScriptInstance(MonoObject* object, MonoMethod* start, MonoMethod* update);
    ~ScriptInstance();

    ScriptInstance(const ScriptInstance&) = delete;
    ScriptInstance& operator=(const ScriptInstance&) = delete;

    void Start();
    void Update();

private:
    void Invoke(MonoMethod* method) const;

    uint32_t gcHandle = 0;
    MonoMethod* awakeMethod = nullptr;
    MonoMethod* startMethod = nullptr;
    MonoMethod* updateMethod = nullptr;
    MonoMethod* postUpdateMehod = nullptr;
};

class ScriptModule : public Module
{
public:
    ScriptModule() = default;
    ~ScriptModule();

    bool Init() override;
    void Start() override;  // Temporal
    void Update(float dt) override; // Temporal

    bool IsInitialized() const { return domain != nullptr; }

    // Create an instance of the class C# indicated.
    std::unique_ptr<ScriptInstance> CreateInstance(const std::string& nameSpace, const std::string& className);

private:
    MonoDomain* domain      = nullptr;
    MonoAssembly* assembly  = nullptr;
    MonoImage* image        = nullptr;

    std::unique_ptr<ScriptInstance> testScript; // Temporal, erase when ScriptComponent is created
};