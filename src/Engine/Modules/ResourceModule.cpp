#include "ResourceModule.h"
#include <PrintLog/Log.h>
#include <Utility/Timer.h>

namespace Engine
{
    ResourceModule::ResourceModule()
    {
        shaderManager = AddResourceModule<ShaderManager>();
        materialManager = AddResourceModule<MaterialManager>();
    }

    bool ResourceModule::Init()
    {
        Timer timer = Timer();

        for (const auto& resource : resourcesList)
            resource->Init();

        LOG("Resource Module Init Timer: ", timer.ReadMSec(), "ms");
        return true;
    }

    void ResourceModule::Update(float dt)
    {
        for (const auto& resource : resourcesList)
            resource->Update(dt);
    }

    void ResourceModule::Destroy()
    {
        for (auto it = resourcesList.rbegin(); it != resourcesList.rend(); ++it)
            (*it)->Destroy();

        shaderManager.reset();
        materialManager.reset();
        resourcesList.clear();
    }
}