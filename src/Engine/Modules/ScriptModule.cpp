#include "ScriptModule.h"

#include <PrintLog/Log.h>
#include <SDL3/SDL.h>

#include <cctype>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <mutex>
#include <sstream>
#include <system_error>
#include <thread>
#include <vector>

#include <mono/jit/jit.h>
#include <mono/metadata/assembly.h>
#include <mono/metadata/class.h>
#include <mono/metadata/image.h>
#include <mono/metadata/object.h>
#include <mono/metadata/loader.h>
#include <mono/metadata/mono-gc.h>
#include <mono/metadata/appdomain.h>

#include <GameObject/GameObject.h>
#include <Utility/FileSystem.h>
#include <Components/SubComponents/ScriptBindings.h>

namespace fs = std::filesystem;

namespace Engine
{
    ScriptModule* ScriptModule::Instance = nullptr;

    static int liveInstances = 0;

    static fs::path GetScriptingDir()
    {
        const char* basePath = SDL_GetBasePath();
        return fs::path(basePath ? basePath : "") / "Scripting";
    }

    static MonoAssembly* LoadAssemblyFromFile(const std::string& path)
    {
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file) return nullptr;

        std::streamsize size = file.tellg();
        file.seekg(0, std::ios::beg);

        std::vector<char> data(static_cast<size_t>(size));
        if (!file.read(data.data(), size)) return nullptr;

        MonoImageOpenStatus status = MONO_IMAGE_OK;

        MonoImage* img = mono_image_open_from_data_with_name(data.data(), static_cast<uint32_t>(data.size()), true, &status, false, path.c_str());
        if (!img || status != MONO_IMAGE_OK) return nullptr;

        MonoAssembly* loaded = mono_assembly_load_from_full(img, path.c_str(), &status, false);
        mono_image_close(img);
        return loaded;
    }

    static bool IsValidClassName(const std::string& name)
    {
        if (name.empty()) return false;
        if (!(std::isalpha(static_cast<unsigned char>(name[0])) || name[0] == '_')) return false;
        for (char c : name)
            if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '_')) return false;
        return true;
    }

    static void Debug_Log_Native(MonoString* message)
    {
        char* text = mono_string_to_utf8(message);
        LOG("C#: ", text);
        mono_free(text);
    }

    static MonoString* MonoBehaviour_GetName_Native(uint64_t gameObjectId)
    {
        auto go = GameObject::FindById(gameObjectId);
        return mono_string_new(mono_domain_get(), go ? go->GetName().c_str() : "");
    }

    static MonoMethod* FindMethod(MonoClass* monoClass, const char* name)
    {
        for (MonoClass* c = monoClass; c; c = mono_class_get_parent(c))
            if (MonoMethod* method = mono_class_get_method_from_name(c, name, 0))
                return method;
        return nullptr;
    }

    static void LogException(MonoObject* exception)
    {
        MonoObject* toStringException = nullptr;
        MonoString* text = mono_object_to_string(exception, &toStringException);
        if (!text || toStringException)
        {
            mono_print_unhandled_exception(exception);
            return;
        }

        char* utf8 = mono_string_to_utf8(text);
        LOG_ERROR("C# exception: ", utf8);
        mono_free(utf8);
    }

    static bool RunScriptBuild(const fs::path& scriptingDir, const fs::path& scriptsDir, std::string& output)
    {
        fs::path csproj = scriptingDir / "GameScripts.csproj";
        fs::path coreDll = scriptingDir / "ScriptingCore.dll";
        fs::path logFile = scriptingDir / "build.log";

        if (!fs::exists(csproj))
        {
            output = "GameScripts.csproj not found next to the executable: " + csproj.string();
            return false;
        }

        std::string cmd = "dotnet build \"" + csproj.generic_string() + "\" -c Debug -nologo -v q"
            + " -o \"" + scriptingDir.generic_string() + "\""
            + " -p:ScriptsDir=\"" + scriptsDir.generic_string() + "\""
            + " -p:CoreDll=\"" + coreDll.generic_string() + "\""
            + " > \"" + logFile.generic_string() + "\" 2>&1";

        int result = std::system(("\"" + cmd + "\"").c_str());

        std::ifstream log(logFile);
        std::stringstream stream;
        stream << log.rdbuf();
        output = stream.str();

        return result == 0;
    }

    ScriptInstance::ScriptInstance(MonoObject* object, const ScriptMethods& methods) : methods(methods)
    {
        gcHandle = mono_gchandle_new(object, false);
        ++liveInstances;
    }

    ScriptInstance::~ScriptInstance()
    {
        if (gcHandle != 0) mono_gchandle_free(gcHandle);
        --liveInstances;
    }

    void ScriptInstance::Invoke(MonoMethod* method) const
    {
        if (!method) return;

        MonoObject* object = mono_gchandle_get_target(gcHandle);
        MonoObject* exception = nullptr;
        mono_runtime_invoke(method, object, nullptr, &exception);

        if (exception) LogException(exception);
    }

    ScriptModule::ScriptModule() { Instance = this; }

    ScriptModule::~ScriptModule()
    {
        if (compileThread.joinable()) compileThread.join();

        if (rootDomain)
        {
            UnloadScriptDomain();
            mono_jit_cleanup(rootDomain);
            rootDomain = nullptr;
        }

        if (Instance == this) Instance = nullptr;
    }

    int ScriptModule::GetLiveInstanceCount() { return liveInstances; }

    bool ScriptModule::Init()
    {
        if (rootDomain) return true;

        scriptingDir = GetScriptingDir();

        const char* basePath = SDL_GetBasePath();
        std::string base = basePath ? basePath : "";
        std::string libDir = base + "mono/lib";
        std::string etcDir = base + "mono/etc";
        mono_set_dirs(libDir.c_str(), etcDir.c_str());

        rootDomain = mono_jit_init("SplitEngineRuntime");
        if (!rootDomain)
        {
            LOG_ERROR("mono_jit_init failed");
            return false;
        }

        ScriptBindings::RegisterAll();

        mono_add_internal_call("SplitEngine.Debug::Log_Native", (const void*)&Debug_Log_Native);
        mono_add_internal_call("SplitEngine.MonoBehaviour::GetName_Native", (const void*)&MonoBehaviour_GetName_Native);

        if (!LoadScriptDomain()) return false;

        std::error_code ec;
        scriptsDir = FileSystem::AssetsPath(ec);
        if (ec) scriptsDir.clear();
        else
        {
            fs::file_time_type newestScript{};
            const uint64_t signature = ComputeScriptsSignature(&newestScript);

            std::error_code dllEc;
            auto dllTime = fs::last_write_time(scriptingDir / "GameScripts.dll", dllEc);
            const bool upToDate = !dllEc && dllTime >= newestScript;

            lastSignature = upToDate ? signature : 0;
            pendingSignature = signature;
        }

        LOG("Mono initialized");
        return true;
    }

    void ScriptModule::Update(float dt)
    {
        CollectCompileResult();
        TryReload();
        PollScripts();
    }

    bool ScriptModule::LoadScriptDomain()
    {
        scriptDomain = mono_domain_create_appdomain(const_cast<char*>("ScriptDomain"), nullptr);
        if (!scriptDomain)
        {
            LOG_ERROR("Could not create the script domain");
            return false;
        }
        mono_domain_set(scriptDomain, true);

        std::string corePath = (scriptingDir / "ScriptingCore.dll").string();
        LOG("Loading assembly ", corePath);
        assembly = LoadAssemblyFromFile(corePath);
        if (!assembly)
        {
            LOG_ERROR("Could not open ", corePath);
            return false;
        }
        image = mono_assembly_get_image(assembly);

        gameAssembly = nullptr;
        gameImage = nullptr;
        std::string gamePath = (scriptingDir / "GameScripts.dll").string();
        if (fs::exists(gamePath))
        {
            gameAssembly = LoadAssemblyFromFile(gamePath);
            if (gameAssembly) gameImage = mono_assembly_get_image(gameAssembly);
            else LOG_ERROR("Could not open ", gamePath);
        }
        else LOG_WARNING("GameScripts.dll not found (it will be generated when the scripts are compiled)");

        return true;
    }

    void ScriptModule::UnloadScriptDomain()
    {
        if (!scriptDomain) return;

        mono_domain_set(rootDomain, true);

        MonoObject* exception = nullptr;
        mono_domain_try_unload(scriptDomain, &exception);
        if (exception) LogException(exception);

        scriptDomain = nullptr;
        assembly = nullptr;
        image = nullptr;
        gameAssembly = nullptr;
        gameImage = nullptr;
    }

    std::unique_ptr<ScriptInstance> ScriptModule::CreateInstance(const std::string& nameSpace, const std::string& className, uint64_t gameObjectId)
    {
        if (!image || !scriptDomain) return nullptr;

        MonoClass* monoClass = nullptr;
        if (gameImage)  monoClass = mono_class_from_name(gameImage, nameSpace.c_str(), className.c_str());
        if (!monoClass) monoClass = mono_class_from_name(image, nameSpace.c_str(), className.c_str());
        if (!monoClass)
        {
            LOG_ERROR("Class not found: ", className);
            return nullptr;
        }

        MonoClassField* idField = mono_class_get_field_from_name(monoClass, "internalGameObjectId");
        if (!idField)
        {
            LOG_ERROR("Class does not inherit from MonoBehaviour: ", className);
            return nullptr;
        }

        MonoObject* object = mono_object_new(scriptDomain, monoClass);
        mono_field_set_value(object, idField, &gameObjectId);
        mono_runtime_object_init(object);

        ScriptMethods methods;
        methods.awake       = FindMethod(monoClass, "Awake");
        methods.onEnable    = FindMethod(monoClass, "OnEnable");
        methods.start       = FindMethod(monoClass, "Start");
        methods.update      = FindMethod(monoClass, "Update");
        methods.lateUpdate  = FindMethod(monoClass, "LateUpdate");
        methods.onDisable   = FindMethod(monoClass, "OnDisable");
        methods.onDestroy   = FindMethod(monoClass, "OnDestroy");

        return std::make_unique<ScriptInstance>(object, methods);
    }

    bool ScriptModule::CreateScriptFile(const fs::path& folder, const std::string& className, std::string* error)
    {
        auto fail = [&](const std::string& message)
            {
                if (error) *error = message;
                return false;
            };

        if (!IsValidClassName(className)) return fail("Invalid class name: use letters, numbers and '_' (it cannot start with a number)");

        std::error_code ec;
        fs::create_directories(folder, ec);

        fs::path file = folder / (className + ".cs");
        if (fs::exists(file)) return fail("A script with this name already exists");

        std::ofstream out(file);
        if (!out.good()) return fail("Could not create the file: " + file.string());

        out << "using SplitEngine;\n"
            << "\n"
            << "public class " << className << " : MonoBehaviour\n"
            << "{\n"
            << "    void Start()\n"
            << "    {\n"
            << "    }\n"
            << "\n"
            << "    void Update()\n"
            << "    {\n"
            << "    }\n"
            << "}\n";

        return true;
    }

    uint64_t ScriptModule::ComputeScriptsSignature(fs::file_time_type* newest) const
    {
        uint64_t signature = 0;
        std::error_code ec;

        for (fs::recursive_directory_iterator it(scriptsDir, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec))
        {
            std::error_code fileEc;
            if (!it->is_regular_file(fileEc) || it->path().extension() != ".cs") continue;

            auto writeTime = fs::last_write_time(it->path(), fileEc);
            auto size = fs::file_size(it->path(), fileEc);
            if (fileEc) continue;

            uint64_t h = std::hash<std::string>{}(it->path().string());
            h ^= static_cast<uint64_t>(writeTime.time_since_epoch().count()) * 1099511628211ull;
            h ^= static_cast<uint64_t>(size) << 1;
            signature += h;

            if (newest && writeTime > *newest) *newest = writeTime;
        }
        return signature;
    }

    void ScriptModule::RequestCompile()
    {
        if (compiling || scriptsDir.empty()) return;

        lastSignature = ComputeScriptsSignature();
        pendingSignature = lastSignature;

        compiling = true;
        LOG("Compiling C# scripts in the background...");

        if (compileThread.joinable()) compileThread.join();

        const fs::path scripting = scriptingDir;
        const fs::path scripts = scriptsDir;
        compileThread = std::thread([this, scripting, scripts]
            {
                std::string output;
                bool ok = RunScriptBuild(scripting, scripts, output);
                {
                    std::lock_guard<std::mutex> lock(outputMutex);
                    compileOutput = std::move(output);
                }
                compileSucceeded = ok;
                compileFinished = true;
            });
    }

    void ScriptModule::CollectCompileResult()
    {
        if (!compileFinished.exchange(false)) return;

        if (compileThread.joinable()) compileThread.join();
        compiling = false;

        std::lock_guard<std::mutex> lock(outputMutex);
        if (compileSucceeded)
        {
            LOG("Scripts compiled");
            reloadPending = true;
        }
        else LOG_ERROR("Script compilation failed:\n", compileOutput);
    }

    void ScriptModule::TryReload()
    {
        if (!reloadPending || compiling) return;

        if (GetLiveInstanceCount() > 0)
        {
            if (!reloadAnnounced)
            {
                LOG("The scripts will be reloaded when the Play mode stops");
                reloadAnnounced = true;
            }
            return;
        }

        reloadPending = false;
        reloadAnnounced = false;

        UnloadScriptDomain();
        if (LoadScriptDomain()) LOG("Scripts reloaded");
    }

    void ScriptModule::PollScripts()
    {
        if (compiling || scriptsDir.empty()) return;

        const auto now = std::chrono::steady_clock::now();
        if (now - lastPoll < std::chrono::milliseconds(500)) return;
        lastPoll = now;

        const uint64_t signature = ComputeScriptsSignature();
        if (signature == lastSignature)
        {
            pendingSignature = signature;
            return;
        }

        if (signature != pendingSignature)
        {
            pendingSignature = signature;
            return;
        }

        RequestCompile();
    }
}