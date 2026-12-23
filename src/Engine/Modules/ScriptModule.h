#pragma once
#include <atomic>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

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
        MonoMethod* awake       = nullptr;
        MonoMethod* onEnable    = nullptr;
        MonoMethod* start       = nullptr;
        MonoMethod* update      = nullptr;
        MonoMethod* lateUpdate  = nullptr;
        MonoMethod* onDisable   = nullptr;
        MonoMethod* onDestroy   = nullptr;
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
        void Update(float dt) override;

        bool IsInitialized() const { return rootDomain != nullptr; }

        // Creates an instance of the indicated C# class and gives it the ID of its GameObject
        std::unique_ptr<ScriptInstance> CreateInstance(const std::string& nameSpace, const std::string& className, uint64_t gameObjectId);

        // Creates cs from a template
        static bool CreateScriptFile(const std::filesystem::path& folder, const std::string& className, std::string* error = nullptr);

        // Starts a compilation in the background
        void RequestCompile();
        bool IsCompiling() const { return compiling; }

        // Number of script instances alive. The scripts can only be reloaded when it is 0
        static int GetLiveInstanceCount();

    private:
        bool LoadScriptDomain();
        void UnloadScriptDomain();

        void CollectCompileResult();
        void TryReload();
        void PollScripts();
        uint64_t ComputeScriptsSignature(std::filesystem::file_time_type* newest = nullptr) const;

    private:
        static ScriptModule* Instance;

        MonoDomain* rootDomain = nullptr;
        MonoDomain* scriptDomain = nullptr;

        MonoAssembly* assembly = nullptr;
        MonoImage* image = nullptr;

        MonoAssembly* gameAssembly = nullptr;
        MonoImage* gameImage = nullptr;

        std::filesystem::path scriptingDir;
        std::filesystem::path scriptsDir;

        uint64_t lastSignature = 0;    // State of the .cs files at the last compilation
        uint64_t pendingSignature = 0;    // Used to wait until the files stop changing
        std::chrono::steady_clock::time_point lastPoll{};

        std::atomic<bool> compiling{ false };
        std::atomic<bool> compileFinished{ false };
        std::atomic<bool> compileSucceeded{ false };
        std::string compileOutput;
        std::mutex outputMutex;
        std::thread compileThread;

        bool reloadPending = false;
        bool reloadAnnounced = false;
    };
}