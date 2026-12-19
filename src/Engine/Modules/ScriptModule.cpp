#include "ScriptModule.h"

#include <PrintLog/Log.h>
#include <SDL3/SDL.h>

#include <cctype>
#include <cstdlib>
#include <fstream>
#include <sstream>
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
#include <Components/SubComponents/ScriptBindings.h>

namespace fs = std::filesystem;

namespace Engine
{
    ScriptModule* ScriptModule::Instance = nullptr;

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

    ScriptInstance::ScriptInstance(MonoObject* object, const ScriptMethods& methods) : methods(methods)
    {
        gcHandle = mono_gchandle_new(object, false);
    }

    ScriptInstance::~ScriptInstance()
    {
        if (gcHandle != 0) mono_gchandle_free(gcHandle);
    }

    void ScriptInstance::Invoke(MonoMethod* method) const
    {
        if (!method) return;

        MonoObject* object = mono_gchandle_get_target(gcHandle);
        MonoObject* exception = nullptr;
        mono_runtime_invoke(method, object, nullptr, &exception); // Change to: mono_method_get_unmanaged_thunk

        if (exception) LogException(exception);
    }

    ScriptModule::ScriptModule() { Instance = this; }

    ScriptModule::~ScriptModule()
    {
        if (domain)
        {
            mono_jit_cleanup(domain);
            domain = nullptr;
            assembly = nullptr;
            image = nullptr;
            gameAssembly = nullptr;
            gameImage = nullptr;
        }

        if (Instance == this) Instance = nullptr;
    }

    bool ScriptModule::Init()
    {
		return true; // Remove after 2nd assignment
        if (domain) return true;

        const char* basePath = SDL_GetBasePath();
        std::string base = basePath ? basePath : "";
        std::string libDir = base + "mono/lib";
        std::string etcDir = base + "mono/etc";
        mono_set_dirs(libDir.c_str(), etcDir.c_str());

        domain = mono_jit_init("SplitEngineRuntime");
        if (!domain)
        {
            LOG_ERROR("Mono: mono_jit_init failed");
            return false;
        }

        ScriptBindings::RegisterAll();

        mono_add_internal_call("SplitEngine.Debug::Log_Native", (const void*)&Debug_Log_Native);
        mono_add_internal_call("SplitEngine.MonoBehaviour::GetName_Native", (const void*)&MonoBehaviour_GetName_Native);

        std::string corePath = (GetScriptingDir() / "ScriptingCore.dll").string();
        LOG("Loading assembly ", corePath);
        assembly = LoadAssemblyFromFile(corePath);
        if (!assembly)
        {
            LOG_ERROR("Could not open ", corePath);
            return false;
        }
        image = mono_assembly_get_image(assembly);

        std::string gamePath = (GetScriptingDir() / "GameScripts.dll").string();
        if (fs::exists(gamePath))
        {
            gameAssembly = LoadAssemblyFromFile(gamePath);
            if (gameAssembly) gameImage = mono_assembly_get_image(gameAssembly);
            else LOG_ERROR("Could not open ", gamePath);
        }
        else LOG_WARNING("GameScripts.dll not found (compile the scripts to generate it)");

        LOG("Mono initialized");
        return true;
    }

    std::unique_ptr<ScriptInstance> ScriptModule::CreateInstance(const std::string& nameSpace, const std::string& className, uint64_t gameObjectId)
    {
        if (!image) return nullptr;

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

        MonoObject* object = mono_object_new(domain, monoClass);
        mono_field_set_value(object, idField, &gameObjectId);
        mono_runtime_object_init(object);

        ScriptMethods methods;
        methods.awake = FindMethod(monoClass, "Awake");
        methods.onEnable = FindMethod(monoClass, "OnEnable");
        methods.start = FindMethod(monoClass, "Start");
        methods.update = FindMethod(monoClass, "Update");
        methods.lateUpdate = FindMethod(monoClass, "LateUpdate");
        methods.onDisable = FindMethod(monoClass, "OnDisable");
        methods.onDestroy = FindMethod(monoClass, "OnDestroy");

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

    bool ScriptModule::CompileScripts(const fs::path& scriptsDir)
    {
        return true; // Remove after 2nd assignment
        fs::path scriptingDir = GetScriptingDir();
        fs::path csproj = scriptingDir / "GameScripts.csproj";
        fs::path coreDll = scriptingDir / "ScriptingCore.dll";
        fs::path logFile = scriptingDir / "build.log";

        if (!fs::exists(csproj))
        {
            LOG_ERROR("GameScripts.csproj not found next to the executable: ", csproj.string());
            return false;
        }

        std::string cmd = "dotnet build \"" + csproj.generic_string() + "\" -c Debug -nologo -v q"
            + " -o \"" + scriptingDir.generic_string() + "\""
            + " -p:ScriptsDir=\"" + scriptsDir.generic_string() + "\""
            + " -p:CoreDll=\"" + coreDll.generic_string() + "\""
            + " > \"" + logFile.generic_string() + "\" 2>&1";

        LOG("Compiling C# scripts...");

        int result = std::system(("\"" + cmd + "\"").c_str());

        std::ifstream log(logFile);
        std::stringstream output;
        output << log.rdbuf();

        if (result != 0)
        {
            LOG_ERROR("Script compilation failed:\n", output.str());
            return false;
        }

        LOG("Scripts compiled. Restart the editor to load the new scripts.");
        return true;
    }
}