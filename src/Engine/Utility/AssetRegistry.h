#pragma once
#include <functional>
#include <string>
#include <memory>
#include "IAsset.h"
#include <unordered_map>
#include <Utility/FileSystem.h>
#include <PrintLog/Log.h>

class AssetRegistry
{
public:
    static AssetRegistry& Get() 
    { 
        static AssetRegistry instance; 
        return instance; 
    }

    // To load an asset by a path
    using Loader = std::function<std::shared_ptr<IAsset>(const std::filesystem::path&)>;

    void Register(const std::string& extension, Loader loader)
    {
        loaders[extension] = std::move(loader);
    }

    std::shared_ptr<IAsset> Load(const std::filesystem::path& path) const
    {
        auto it = loaders.find(path.extension().string());
        if (it == loaders.end()) return nullptr;

        auto asset = it->second(path);
        if (!asset) LOG_WARNING("Load returned null for path: ", path.string());
        return asset;
    }

    bool CanShowInInspector(const std::filesystem::path& path) const
    {
        return loaders.count(path.extension().string()) > 0;
    }

private:
    std::unordered_map<std::string, Loader> loaders;
};