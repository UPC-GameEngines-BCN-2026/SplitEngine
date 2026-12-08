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
    using AssetLoader = std::function<std::shared_ptr<IAsset>(const std::filesystem::path&)>;
    using MetaLoader = std::function<Meta*(const std::filesystem::path&)>;

    void RegisterAsset(const std::string& extension, AssetLoader loader)
    {
        assetLoaders[extension] = std::move(loader);
    }

    void RegisterMeta(const std::string& extension, MetaLoader loader)
    {
        metaLoaders[extension] = std::move(loader);
    }

    std::shared_ptr<IAsset> LoadAsset(const std::filesystem::path& path) const
    {
        auto it = assetLoaders.find(path.extension().string());
        if (it == assetLoaders.end()) return nullptr;

        auto asset = it->second(path);
        if (!asset) LOG_WARNING("Load returned null for path: ", path.string());
        return asset;
    }

    Meta* LoadMeta(const std::filesystem::path& path) const
    {
        auto it = metaLoaders.find(path.extension().string());
        if (it == metaLoaders.end()) return nullptr;

        auto asset = it->second(path);
        if (!asset) LOG_WARNING("Load returned null for path: ", path.string());
        return asset;
    }

    bool IsAsset(const std::filesystem::path& path) const
    {
        return assetLoaders.count(path.extension().string()) > 0;
    }

    bool IsMeta(const std::filesystem::path& path) const
    {
        return metaLoaders.count(path.extension().string()) > 0;
    }

private:
    std::unordered_map<std::string, AssetLoader> assetLoaders;
    std::unordered_map<std::string, MetaLoader> metaLoaders;
};