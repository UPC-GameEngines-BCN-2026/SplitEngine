#pragma once
#include <functional>
#include <string>
#include <memory>
#include "IAsset.h"
#include <unordered_map>
#include <Utility/FileSystem.h>
#include <PrintLog/Log.h>

namespace Engine
{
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
        using MetaLoader = std::function<Meta* (const std::filesystem::path&)>;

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
            std::string ext = path.extension().string();
            for (auto& c : ext) c = std::tolower(c);

            auto it = assetLoaders.find(ext);
            if (it == assetLoaders.end()) return nullptr;

            auto asset = it->second(path);
            if (!asset) LOG_WARNING("Load returned null for path: ", path.string());
            return asset;
        }

        Meta* LoadMeta(const std::filesystem::path& path) const
        {
            std::string ext = path.extension().string();
            for (auto& c : ext) c = std::tolower(c);

            auto it = metaLoaders.find(ext);
            if (it == metaLoaders.end()) return nullptr;

            auto asset = it->second(path);
            if (!asset) LOG_WARNING("Load returned null for path: ", path.string());
            return asset;
        }

        bool IsAsset(const std::filesystem::path& path) const
        {
            std::string ext = path.extension().string();
            for (auto& c : ext) c = std::tolower(c);
            return assetLoaders.count(ext) > 0;
        }

        bool IsMeta(const std::filesystem::path& path) const
        {
            std::string ext = path.extension().string();
            for (auto& c : ext) c = std::tolower(c);
            return metaLoaders.count(ext) > 0;
        }

    private:
        std::unordered_map<std::string, AssetLoader> assetLoaders;
        std::unordered_map<std::string, MetaLoader> metaLoaders;
    };
}