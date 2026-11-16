#include "ResourceModule.h"
#include <PrintLog/Log.h>

ResourceModule::ResourceModule()
{
    shaderManager = AddResourceModule<ShaderManager>();
    materialManager = AddResourceModule<MaterialManager>();
}

bool ResourceModule::Init()
{
    for (const auto& resource : resourcesList)
        resource->Init();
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
    resourcesList.clear();
}
