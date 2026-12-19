#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <filesystem>

#include "Module.h"

extern "C" {
    typedef struct _MonoDomain   MonoDomain;
    typedef struct _MonoAssembly MonoAssembly;
    typedef struct _MonoImage    MonoImage;
    typedef struct _MonoObject   MonoObject;
    typedef struct _MonoMethod   MonoMethod;
}

namespace Engine
{
    struct ScriptMethods
    {
        MonoMethod* awake = nullptr;
        MonoMethod* onEnable = nullptr;
        MonoMethod* start = nullptr;
        MonoMethod* update = nullptr;
        MonoMethod* lateUpdate = nullptr;
        MonoMethod* onDisable = nullptr;
        MonoMethod* onDestroy = nullptr;
    };

    class ScriptInstance
    {
    public:
        ScriptInstance(MonoObject* object, const ScriptMethods& methods);
        ~ScriptInstance();

        ScriptInstance(const ScriptInstance&) = delete;
        ScriptInstance& operator=(const ScriptInstance&) = delete;

        void Awake()        { Invoke(methods.awake); }
        void OnEnable()     { Invoke(methods.onEnable); }
        void Start()        { Invoke(methods.start); }
        void Update()       { Invoke(methods.update); }
        void LateUpdate()   { Invoke(methods.lateUpdate); }
        void OnDisable()    { Invoke(methods.onDisable); }
        void OnDestroy()    { Invoke(methods.onDestroy); }

    private:
        void Invoke(MonoMethod* method) const;

        uint32_t gcHandle = 0;
        ScriptMethods methods;
    };

    class ScriptModule : public Module
    {
    public:
        ScriptModule();
        ~ScriptModule();

        static ScriptModule& Get() { return *Instance; }

        bool Init() override;

        bool IsInitialized() const { return domain != nullptr; }

        // Creates an instance of the indicated C# class and gives it the ID of its GameObject
        std::unique_ptr<ScriptInstance> CreateInstance(const std::string& nameSpace, const std::string& className, uint64_t gameObjectId);

        // Creates cs from a template
        static bool CreateScriptFile(const std::filesystem::path& folder, const std::string& className, std::string* error = nullptr);

        // Compiles every cs found in Assets into Scripting/GameScripts.dll
        bool CompileScripts(const std::filesystem::path& scriptsDir);

    private:
        static ScriptModule* Instance;

        MonoDomain* domain = nullptr;

        MonoAssembly* assembly = nullptr;
        MonoImage* image = nullptr;

        MonoAssembly* gameAssembly = nullptr;
        MonoImage* gameImage = nullptr;
    };
}