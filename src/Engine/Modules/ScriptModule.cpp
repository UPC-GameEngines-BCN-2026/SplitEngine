#include "ScriptModule.h"

#include <PrintLog/Log.h>
#include <SDL3/SDL.h>

#include <mono/jit/jit.h>
#include <mono/metadata/assembly.h>
#include <mono/metadata/object.h>
#include <mono/metadata/loader.h>
#include <mono/metadata/mono-gc.h>
#include <mono/metadata/appdomain.h>

static constexpr const char* SCRIPT_ASSEMBLY_PATH = "Scripting/ScriptingCore.dll";

static void Debug_Log_Native(MonoString* message)
{
    char* text = mono_string_to_utf8(message);
    LOG("C#: ", text);
    mono_free(text);
}

ScriptInstance::ScriptInstance(MonoObject* object, MonoMethod* awake, MonoMethod* start, MonoMethod* update, MonoMethod* postUpdate) : 
    awakeMethod(awake), startMethod(start), updateMethod(update), postUpdateMethod(postUpdate)
{
    gcHandle = mono_gchandle_new(object, false);
}

ScriptInstance::~ScriptInstance()
{
    if (gcHandle != 0) mono_gchandle_free(gcHandle);
}

void ScriptInstance::Awake() { Invoke(awakeMethod); }
void ScriptInstance::Start() { Invoke(startMethod); }
void ScriptInstance::Update() { Invoke(updateMethod); }
void ScriptInstance::PostUpdate() { Invoke(postUpdateMethod); }

void ScriptInstance::Invoke(MonoMethod* method) const
{
    if (!method) return;

    MonoObject* object = mono_gchandle_get_target(gcHandle);
    MonoObject* exception = nullptr;
    mono_runtime_invoke(method, object, nullptr, &exception);

    if (exception) mono_print_unhandled_exception(exception);
}

ScriptModule::~ScriptModule()
{
    if (domain)
    {
        mono_jit_cleanup(domain);
        domain = nullptr;
        assembly = nullptr;
        image = nullptr;
    }
}

bool ScriptModule::Init()
{
    if (domain) return true;

    const char* basePath = SDL_GetBasePath();
    std::string base = basePath ? basePath : "";
    std::string libDir = base + "mono/lib";
    std::string etcDir = base + "mono/etc";
    LOG("Mono: lib dir = ", libDir);
    mono_set_dirs(libDir.c_str(), etcDir.c_str());

    domain = mono_jit_init("SplitEngineRuntime");
    if (!domain)
    {
        LOG_ERROR("Mono: mono_jit_init failed");
        return false;
    }

    mono_add_internal_call("SplitEngine.Debug::Log_Native", (const void*)&Debug_Log_Native);

    std::string dllPath = base + SCRIPT_ASSEMBLY_PATH;
    LOG("Mono: loading assembly ", dllPath);
    assembly = mono_domain_assembly_open(domain, dllPath.c_str());
    if (!assembly)
    {
        LOG_ERROR("Mono: could not open ", dllPath);
        return false;
    }

    image = mono_assembly_get_image(assembly);
    LOG("Mono initialized");
    return true;
}

std::unique_ptr<ScriptInstance> ScriptModule::CreateInstance(const std::string& nameSpace, const std::string& className)
{
    if (!image) return nullptr;

    MonoClass* monoClass = mono_class_from_name(image, nameSpace.c_str(), className.c_str());
    if (!monoClass)
    {
        LOG_ERROR("Mono: class not found: ", className);
        return nullptr;
    }

    MonoObject* object = mono_object_new(domain, monoClass);
    mono_runtime_object_init(object);

    MonoMethod* awake = mono_class_get_method_from_name(monoClass, "Awake", 0);
    MonoMethod* start = mono_class_get_method_from_name(monoClass, "Start", 0);
    MonoMethod* update = mono_class_get_method_from_name(monoClass, "Update", 0);
    MonoMethod* postUpdate = mono_class_get_method_from_name(monoClass, "PostUpdate", 0);

    return std::make_unique<ScriptInstance>(object, awake, start, update, postUpdate);
}