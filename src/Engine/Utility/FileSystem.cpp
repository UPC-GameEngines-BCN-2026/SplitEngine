#include "FileSystem.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <Windows.h>
#include <shellapi.h>
#include <iostream>
#include <fstream>
#include <thread>
#include <PrintLog/Log.h>
#include <Utility/Json.h>
#include <Geometry/ModelImporter.h>
#include "MetaFiles/AssetMeta.h"
#include "Modules/EngineClass.h"
#include "Resources/ResourceManager.h"
#include <Audio/AudioClip.h>
#include <Render/Shader.h>

namespace Engine
{
    const fs::path FileSystem::ASSETS_FOLDER_NAME = "Assets";
    const fs::path FileSystem::LIBRARY_FOLDER_NAME = "Library";

    static bool IsImportableExtension(const std::string& ext)
    {
        return ext == ".fbx" || ext == ".mesh" || Texture::textureExtensions.count(ext) || AudioClip::audioExtensions.count(ext) || Shader::shaderExtensions.count(ext);
    }

    static void RemoveLibraryData(const fs::path& metaFile)
    {
        Meta m = Json::Load<Meta>(metaFile.string().c_str());
        std::error_code ec;
        if (m.m_guid != 0) fs::remove_all(FileSystem::LibraryPath(ec) / std::to_string(m.m_guid), ec);
    }

    void FileSystem::SetWorkingDirectory(const char* basePath)
    {
        namespace fs = std::filesystem;

        if (!basePath) return;

        fs::path dir = fs::path(basePath);

        for (int i = 0; i < 5; ++i)
        {
            if (!dir.has_parent_path() || dir == dir.parent_path()) break;
            dir = dir.parent_path();
            if (fs::exists(dir / "Assets"))
            {
                fs::current_path(dir);
                return;
            }
        }
    }

    std::vector<Asset> FileSystem::GetAssetsByExtension(const std::unordered_set<fs::path>& ext, std::error_code& ec, bool showExtension, const fs::path& path, bool fromLib)
    {
        std::vector<Asset> assets;

        fs::path assetsDir = AssetsPath(ec);

        fs::path dir;
        if (path == "") dir = assetsDir;
        else dir = path;

        if (ec || !fs::is_directory(dir, ec)) return assets;

        fs::directory_iterator dirIt(dir, fs::directory_options::skip_permission_denied, ec);
        if (ec) return assets;

        for (const fs::directory_entry& dirEntry : dirIt)
        {
            std::error_code e2;

            if (dirEntry.is_directory(e2))
            {
                std::vector<Asset> subAssets = GetAssetsByExtension(ext, ec, showExtension, dirEntry, fromLib);
                assets.insert(assets.end(), subAssets.begin(), subAssets.end());
            }

            e2.clear();

            std::string extension = dirEntry.path().extension().string();
            for (auto& c : extension) c = std::tolower(c);
            if (!ext.count(extension)) continue;

            fs::path root = assetsDir;
            if (fromLib) root = LibraryPath(ec);
            
            Asset asset;
            if (IsImportableExtension(extension))
            {
                fs::path p = dirEntry.path();
                if (!HasValidMetaFile(p, ec)) continue;
                fs::path metaP = GetMetaPath(p, ec);

                asset.id = Json::Load<Meta>(metaP.string().c_str()).m_guid;
                asset.path = p;
                asset.relative = Relative(asset.path.parent_path(), ec, root);
                asset.name = showExtension ? ToUtf8(asset.path.filename()) : asset.path.stem().string();
                if (e2) asset.readError = true;
            }
            else {
                asset.id = 0;
                asset.path = dirEntry.path();
                asset.relative = Relative(asset.path.parent_path(), ec, root);
                asset.name = showExtension ? ToUtf8(asset.path.filename()) : asset.path.stem().string();
                if (e2) asset.readError = true;
            }

            e2.clear();

            assets.push_back(std::move(asset));
        }

        // when it has ended with /Assets folder, it queries the /Library folder, and then sorts everything
        if (fromLib && path == "")
        {
            const fs::path& libPath = BasePath(ec) / LIBRARY_FOLDER_NAME;
            std::vector<Asset> libAssets = GetAssetsByExtension(ext, ec, showExtension, libPath, true);
            assets.insert(assets.end(), libAssets.begin(), libAssets.end());

            std::sort(assets.begin(), assets.end(), [](Asset& a1, Asset& a2) { return a1.name > a2.name; });
        }

        return assets;
    }

    fs::path FileSystem::CrateAssetsIfNotExists(std::error_code& ec) {
        fs::path assetsPath = BasePath(ec) / ASSETS_FOLDER_NAME;
        return CrateDirIfNotExists(assetsPath, ec);
    }

    fs::path FileSystem::CrateLibraryIfNotExists(std::error_code& ec) {
        const fs::path& libPath = BasePath(ec) / LIBRARY_FOLDER_NAME;
        return CrateDirIfNotExists(libPath, ec);
    }

    fs::path FileSystem::CrateDirIfNotExists(const fs::path& path, std::error_code& ec) {
        if (!Exists(path, ec)) ec = CreateDir(path);
        return path;
    }

    fs::path FileSystem::Resolve(const fs::path& path, std::error_code& ec)
    {
        fs::path canon = fs::canonical(path, ec);
        if (ec) return {};

        if (!fs::is_directory(canon, ec))
        {
            if (!ec) ec = std::make_error_code(std::errc::not_a_directory);
            return {};
        }
        return canon;
    }

    fs::path FileSystem::ParentOf(const fs::path& path)
    {
        fs::path parent = path.parent_path();
        return parent.empty() ? path : parent;
    }

    std::vector<FileEntry> FileSystem::ListDirectory(const fs::path& directory, std::error_code& ec, const std::unordered_set<fs::path>& excludedExtensions)
    {
        std::vector<FileEntry> result;

        fs::directory_iterator dirIt(directory, fs::directory_options::skip_permission_denied, ec);
        if (ec) return result;

        for (const fs::directory_entry& dirEntry : dirIt)
        {
            std::error_code e2;
            if (excludedExtensions.count(dirEntry.path().extension())) continue;
            FileEntry fileEntry;
            fileEntry.path  = dirEntry.path();
            fileEntry.name  = ToUtf8(fileEntry.path.filename());
            fileEntry.isDir = dirEntry.is_directory(e2);

            if (!fileEntry.isDir)
            {
                e2.clear();
                fileEntry.size = dirEntry.is_regular_file(e2) ? dirEntry.file_size(e2) : 0;
                if (e2) fileEntry.size = 0;
            }

            e2.clear();
            auto ft = dirEntry.last_write_time(e2);
            fileEntry.modified = e2 ? 0 : ToTimeT(ft);

            result.push_back(std::move(fileEntry));
        }
        return result;
    }

    void FileSystem::Sort(std::vector<FileEntry>& entries, SortColumn column, bool ascending)
    {
        std::sort(entries.begin(), entries.end(), [column, ascending](const FileEntry& a, const FileEntry& b)
        {
            if (a.isDir != b.isDir) return a.isDir;

            int cmp = 0;
            switch (column)
            {
                case SortColumn::Size:     cmp = (a.size < b.size) ? -1 : (a.size > b.size) ? 1 : 0; break;
                case SortColumn::Modified: cmp = (a.modified < b.modified) ? -1 : (a.modified > b.modified) ? 1 : 0; break;
                case SortColumn::Name:     break;
            }
            if (cmp == 0) cmp = ToLower(a.name).compare(ToLower(b.name));

            return ascending ? (cmp < 0) : (cmp > 0);
        });
    }

    std::vector<int> FileSystem::Filter(const std::vector<FileEntry>& entries, const FilterOptions& options)
    {
        std::vector<int> visible;
        visible.reserve(entries.size());
        const std::string lower = ToLower(options.text);

        for (int i = 0; i < entries.size(); ++i)
        {
            const FileEntry& e = entries[i];

            if (!options.showHidden && !e.name.empty() && e.name[0] == '.') continue;
            if (!lower.empty() && ToLower(e.name).find(lower) == std::string::npos) continue;
            if (!e.isDir && !options.extensions.empty())
            {
                const std::string extenstion = ToLower(ToUtf8(e.path.extension()));
                if (std::find(options.extensions.begin(), options.extensions.end(), extenstion) == options.extensions.end()) continue;
            }
            visible.push_back(i);
        }
        return visible;
    }

    fs::path FileSystem::BasePath(std::error_code& ec)
    {
        return fs::current_path(ec);
    }

    fs::path FileSystem::Relative(fs::path path, std::error_code& ec, fs::path from)
    {
        if (from.empty()) from = BasePath(ec);
        path = fs::absolute(path, ec).lexically_normal();
        from = fs::absolute(from, ec).lexically_normal();
        return path.lexically_relative(from);
    }

    fs::path FileSystem::AssetsPath(std::error_code& ec)
    {
        return fs::current_path(ec) / ASSETS_FOLDER_NAME;
    }

    fs::path FileSystem::LibraryPath(std::error_code& ec)
    {
        return fs::current_path(ec) / LIBRARY_FOLDER_NAME;
    }

    bool FileSystem::HasValidMetaFile(const fs::path& assetPath, std::error_code& ec)
    {
        if (assetPath.extension() == ".meta") return false;

        if (assetPath.extension() == ".mesh") {
            Meta m = Json::Load<Meta>(assetPath.string().c_str());
            return m.m_guid != 0;
        }

        fs::path metaPath = GetMetaPath(assetPath, ec);
        if (!Exists(metaPath, ec)) return false;

        Meta m = Json::Load<Meta>(metaPath.string().c_str());
        if (m.m_guid == 0 || m.m_assetPath.empty() || m.m_version != Engine::Get().GetEngineVersion() || m.m_type == UNKNOWN) return false;

        if (GetSize(assetPath, ec) != m.m_sourceSize) return false;
        if (fs::last_write_time(assetPath, ec).time_since_epoch().count() != m.m_sourceTime) return false;
        return true;
    }

    fs::path FileSystem::GetMetaPath(const fs::path& assetPath, std::error_code& ec)
    {
        fs::path metaPath = assetPath;
        return metaPath += ".meta";
    }

    AssetMeta FileSystem::GetMetaForAsset(const fs::path& assetPath, std::error_code& ec)
    {
        const std::string extension = FileSystem::ToLower(assetPath.extension().string());
        bool exists = Exists(GetMetaPath(assetPath, ec), ec);
        fs::path path = FileSystem::Relative(assetPath, ec);

        if (extension == ".fbx")
        {
            ModelMeta modelMeta;
            if (exists) modelMeta = Json::Load<ModelMeta>(FileSystem::GetMetaPath(assetPath, ec).string().c_str());
            else modelMeta = ModelMeta();
            modelMeta.m_assetPath = path.string();
            return modelMeta;
        }
        else if (extension == ".mesh") {
            MeshMeta meshMeta;
            exists = Exists(assetPath, ec);
            if (exists) meshMeta = Json::Load<MeshMeta>(FileSystem::GetMetaPath(assetPath, ec).string().c_str());
            else meshMeta = MeshMeta();
            return meshMeta;
        }
        else if (Texture::textureExtensions.count(extension))
        {
            TextureMeta textureMeta;
            if (exists) textureMeta = Json::Load<TextureMeta>(FileSystem::GetMetaPath(assetPath, ec).string().c_str());
            else textureMeta = TextureMeta();
            textureMeta.m_assetPath = path.string();
            return textureMeta;
        }
        else if (AudioClip::audioExtensions.count(extension))
        {
            AudioMeta audioMeta;
            if (exists) audioMeta = Json::Load<AudioMeta>(FileSystem::GetMetaPath(assetPath, ec).string().c_str());
            else audioMeta = AudioMeta();
            audioMeta.m_assetPath = path.string();
            return audioMeta;
        }
        else if (Shader::shaderExtensions.count(extension)) {
            ShaderMeta shaderMeta;
            fs::path p = assetPath.parent_path() / assetPath.stem().replace_extension(".shader");
            exists = Exists(GetMetaPath(p, ec), ec);
            if (exists) shaderMeta = Json::Load<ShaderMeta>(FileSystem::GetMetaPath(p, ec).string().c_str());
            else shaderMeta = ShaderMeta();
            fs::path frag = assetPath.parent_path() / assetPath.stem().replace_extension(".frag");
            fs::path vert = assetPath.parent_path() / assetPath.stem().replace_extension(".vert");
            fs::path geom = assetPath.parent_path() / assetPath.stem().replace_extension(".geom");
            shaderMeta.m_fragFile = Exists(frag, ec) ? frag.string() : "";
            shaderMeta.m_vertFile = Exists(vert, ec) ? vert.string() : "";
            shaderMeta.m_geomFile = Exists(geom, ec) ? geom.string() : "";
            shaderMeta.m_assetPath = p.string();
            return shaderMeta;
        }
        // else if (scene) ... return SceneMeta();
        // ...
        return Meta(ResourceType::UNKNOWN);
    }

    fs::path FileSystem::AddMetaFile(const fs::path& assetPath, std::error_code& ec)
    {
        UID id = 0;
        const std::string extension = ToLower(assetPath.extension().string());
        if (extension == ".meta") return "";

        AssetMeta metaInfo = GetMetaForAsset(assetPath, ec);

        fs::path metaAssetPath;
        fs::path metaPath;
        bool hasType = false;
        std::visit([&](auto& meta) 
            { 
                metaAssetPath = meta.m_assetPath; 
                metaPath = GetMetaPath(meta.m_assetPath, ec); 
                hasType = meta.m_type != UNKNOWN; 
            }, metaInfo);

        if (!hasType) return "";
        /*
        fs::path path = FileSystem::Relative(assetPath, ec);
        fs::path metaPath = GetMetaPath(path, ec);
        AssetMeta metaInfo = GetMetaForAsset(path, ec);
        if (std::visit([](const auto& meta) { return meta.m_type == UNKNOWN; }, metaInfo)) return "";
        */

        if (!ResourceManager::Get().RegisterResource(metaInfo)) return "";

        std::visit([&](auto& meta) {
            meta.m_assetPath = metaAssetPath.string();
            meta.m_sourceTime = fs::last_write_time(assetPath, ec).time_since_epoch().count();
            meta.m_sourceSize = GetSize(assetPath, ec);
            /*
            meta.m_assetPath = path.string();
            meta.m_sourceTime = fs::last_write_time(path, ec).time_since_epoch().count();
            meta.m_sourceSize = GetSize(path, ec);
            */
            meta.m_version = Engine::Get().GetEngineVersion();
            Json::Save(metaPath.string().c_str(), meta);
        }, metaInfo);
    }

    std::vector<Asset> FileSystem::GetAssetsByExtension(const std::unordered_set<fs::path>& ext, std::error_code& ec, bool showExtension, const fs::path& path, bool fromLib)
    {
        std::vector<Asset> assets;

        fs::path assetsDir = AssetsPath(ec);

        fs::path dir;
        if (path == "") dir = assetsDir;
        else dir = path;

        if (ec || !fs::is_directory(dir, ec)) return assets;

        fs::directory_iterator dirIt(dir, fs::directory_options::skip_permission_denied, ec);
        if (ec) return assets;

        for (const fs::directory_entry& dirEntry : dirIt)
        {
            std::error_code e2;

            if (dirEntry.is_directory(e2))
            {
                std::vector<Asset> subAssets = GetAssetsByExtension(ext, ec, showExtension, dirEntry, fromLib);
                assets.insert(assets.end(), subAssets.begin(), subAssets.end());
            }

            e2.clear();

            std::string extension = dirEntry.path().extension().string();
            for (auto& c : extension) c = std::tolower(c);
            if (!ext.count(extension)) continue;

            fs::path root = assetsDir;
            if (fromLib) root = LibraryPath(ec);

            fs::path p = dirEntry.path();
            if (!HasValidMetaFile(p, ec)) continue;
            fs::path metaP = GetMetaPath(p, ec);

            Asset asset;
            asset.id = Json::Load<Meta>(metaP.string().c_str()).m_guid;
            asset.path = p;
            asset.relative = Relative(asset.path.parent_path(), ec, root);
            asset.name = showExtension ? ToUtf8(asset.path.filename()) : asset.path.stem().string();
            if (e2) asset.readError = true;

            e2.clear();

            assets.push_back(std::move(asset));
        }

        // when it has ended with /Assets folder, it queries the /Library folder, and then sorts everything
        if (path == "")
        {
            const fs::path& libPath = BasePath(ec) / LIBRARY_FOLDER_NAME;
            std::vector<Asset> libAssets = GetAssetsByExtension(ext, ec, showExtension, libPath, true);
            assets.insert(assets.end(), libAssets.begin(), libAssets.end());

            std::sort(assets.begin(), assets.end(), [](Asset& a1, Asset& a2) { return a1.name > a2.name; });
        }

        return assets;
    }

    fs::path FileSystem::CrateAssetsIfNotExists(std::error_code& ec) {
        fs::path assetsPath = BasePath(ec) / ASSETS_FOLDER_NAME;
        return CrateDirIfNotExists(assetsPath, ec);
    }

    fs::path FileSystem::CrateLibraryIfNotExists(std::error_code& ec) {
        const fs::path& libPath = BasePath(ec) / LIBRARY_FOLDER_NAME;
        return CrateDirIfNotExists(libPath, ec);
    }

    fs::path FileSystem::CrateDirIfNotExists(const fs::path& path, std::error_code& ec) {
        if (!Exists(path, ec)) ec = CreateDir(path);
        return path;
    }

    fs::path FileSystem::Resolve(const fs::path& path, std::error_code& ec)
    {
        fs::path canon = fs::canonical(path, ec);
        if (ec) return {};

        if (!fs::is_directory(canon, ec))
        {
            if (!ec) ec = std::make_error_code(std::errc::not_a_directory);
            return {};
        }
        return canon;
    }

    fs::path FileSystem::ParentOf(const fs::path& path)
    {
        fs::path parent = path.parent_path();
        return parent.empty() ? path : parent;
    }

    std::vector<FileEntry> FileSystem::ListDirectory(const fs::path& directory, std::error_code& ec, const std::unordered_set<fs::path>& excludedExtensions)
    {
        std::vector<FileEntry> result;

        fs::directory_iterator dirIt(directory, fs::directory_options::skip_permission_denied, ec);
        if (ec) return result;

        for (const fs::directory_entry& dirEntry : dirIt)
        {
            std::error_code e2;
            if (excludedExtensions.count(dirEntry.path().extension())) continue;
            FileEntry fileEntry;
            fileEntry.path = dirEntry.path();
            fileEntry.name = ToUtf8(fileEntry.path.filename());
            fileEntry.isDir = dirEntry.is_directory(e2);

            if (!fileEntry.isDir)
            {
                e2.clear();
                fileEntry.size = dirEntry.is_regular_file(e2) ? dirEntry.file_size(e2) : 0;
                if (e2) fileEntry.size = 0;
            }

            e2.clear();
            auto ft = dirEntry.last_write_time(e2);
            fileEntry.modified = e2 ? 0 : ToTimeT(ft);

            result.push_back(std::move(fileEntry));
        }
        return result;
    }

    void FileSystem::Sort(std::vector<FileEntry>& entries, SortColumn column, bool ascending)
    {
        std::sort(entries.begin(), entries.end(), [column, ascending](const FileEntry& a, const FileEntry& b)
            {
                if (a.isDir != b.isDir) return a.isDir;

                int cmp = 0;
                switch (column)
                {
                case SortColumn::Size:     cmp = (a.size < b.size) ? -1 : (a.size > b.size) ? 1 : 0; break;
                case SortColumn::Modified: cmp = (a.modified < b.modified) ? -1 : (a.modified > b.modified) ? 1 : 0; break;
                case SortColumn::Name:     break;
                }
                if (cmp == 0) cmp = ToLower(a.name).compare(ToLower(b.name));

                return ascending ? (cmp < 0) : (cmp > 0);
            });
    }

    std::vector<int> FileSystem::Filter(const std::vector<FileEntry>& entries, const FilterOptions& options)
    {
        std::vector<int> visible;
        visible.reserve(entries.size());
        const std::string lower = ToLower(options.text);

        for (int i = 0; i < entries.size(); ++i)
        {
            const FileEntry& e = entries[i];

            if (!options.showHidden && !e.name.empty() && e.name[0] == '.') continue;
            if (!lower.empty() && ToLower(e.name).find(lower) == std::string::npos) continue;
            if (!e.isDir && !options.extensions.empty())
            {
                const std::string extenstion = ToLower(ToUtf8(e.path.extension()));
                if (std::find(options.extensions.begin(), options.extensions.end(), extenstion) == options.extensions.end()) continue;
            }
            visible.push_back(i);
        }
        return visible;
    }

    fs::path FileSystem::BasePath(std::error_code& ec)
    {
        return fs::current_path(ec);
    }

    fs::path FileSystem::Relative(fs::path path, std::error_code& ec, fs::path from)
    {
        if (from.empty()) from = BasePath(ec);
        path = fs::absolute(path, ec).lexically_normal();
        from = fs::absolute(from, ec).lexically_normal();
        return path.lexically_relative(from);
    }

    fs::path FileSystem::AssetsPath(std::error_code& ec)
    {
        return fs::current_path(ec) / ASSETS_FOLDER_NAME;
    }

    fs::path FileSystem::LibraryPath(std::error_code& ec)
    {
        return fs::current_path(ec) / LIBRARY_FOLDER_NAME;
    }

    bool FileSystem::HasValidMetaFile(const fs::path& assetPath, std::error_code& ec)
    {
        if (assetPath.extension() == ".meta") return false;
        fs::path metaPath = GetMetaPath(assetPath, ec);
        if (!Exists(metaPath, ec)) return false;

        Meta m = Json::Load<Meta>(metaPath.string().c_str());
        if (m.m_guid == 0 || m.m_assetPath.empty() || m.m_version != EngineClass::Get().GetEngineVersion() || m.m_type == UNKNOWN) return false;

        if (GetSize(assetPath, ec) != m.m_sourceSize) return false;
        if (fs::last_write_time(assetPath, ec).time_since_epoch().count() != m.m_sourceTime) return false;
        return true;
    }

    fs::path FileSystem::GetMetaPath(const fs::path& assetPath, std::error_code& ec)
    {
        fs::path metaPath = assetPath;
        return metaPath += ".meta";
    }

    AssetMeta FileSystem::GetMetaForAsset(const fs::path& assetPath, std::error_code& ec)
    {
        const std::string extension = FileSystem::ToLower(assetPath.extension().string());
        bool exists = Exists(GetMetaPath(assetPath, ec), ec);
        fs::path path = FileSystem::Relative(assetPath, ec);

        if (extension == ".fbx")
        {
            ModelMeta modelMeta;
            if (exists) modelMeta = Json::Load<ModelMeta>(FileSystem::GetMetaPath(assetPath, ec).string().c_str());
            else modelMeta = ModelMeta();
            modelMeta.m_assetPath = path.string();
            return modelMeta;
        }
        else if (Texture::textureExtensions.count(extension))
        {
            TextureMeta textureMeta;
            if (exists) textureMeta = Json::Load<TextureMeta>(FileSystem::GetMetaPath(assetPath, ec).string().c_str());
            else textureMeta = TextureMeta();
            textureMeta.m_assetPath = path.string();
            return textureMeta;
        }
        else if (AudioClip::audioExtensions.count(extension))
        {
            AudioMeta audioMeta;
            if (exists) audioMeta = Json::Load<AudioMeta>(FileSystem::GetMetaPath(assetPath, ec).string().c_str());
            else audioMeta = AudioMeta();
            audioMeta.m_assetPath = path.string();
            return audioMeta;
        }
        else if (Shader::shaderExtensions.count(extension)) {
            ShaderMeta shaderMeta;
            fs::path p = assetPath.parent_path() / assetPath.stem().replace_extension(".shader");
            exists = Exists(GetMetaPath(p, ec), ec);
            if (exists) shaderMeta = Json::Load<ShaderMeta>(FileSystem::GetMetaPath(p, ec).string().c_str());
            else shaderMeta = ShaderMeta();
            fs::path frag = assetPath.parent_path() / assetPath.stem().replace_extension(".frag");
            fs::path vert = assetPath.parent_path() / assetPath.stem().replace_extension(".vert");
            fs::path geom = assetPath.parent_path() / assetPath.stem().replace_extension(".geom");
            shaderMeta.m_fragFile = Exists(frag, ec) ? frag.string() : "";
            shaderMeta.m_vertFile = Exists(vert, ec) ? vert.string() : "";
            shaderMeta.m_geomFile = Exists(geom, ec) ? geom.string() : "";
            shaderMeta.m_assetPath = p.string();
            return shaderMeta;
        }
        // else if (scene) ... return SceneMeta();
        // ...
        return Meta(ResourceType::UNKNOWN);
    }

    fs::path FileSystem::AddMetaFile(const fs::path& assetPath, std::error_code& ec)
    {
        UID id = 0;
        const std::string extension = ToLower(assetPath.extension().string());
        if (extension == ".meta") return "";

        AssetMeta metaInfo = GetMetaForAsset(assetPath, ec);

        fs::path metaAssetPath;
        fs::path metaPath;
        bool hasType = false;
        std::visit([&](auto& meta)
            {
                metaAssetPath = meta.m_assetPath;
                metaPath = GetMetaPath(meta.m_assetPath, ec);
                hasType = meta.m_type != UNKNOWN;
            }, metaInfo);

        if (!hasType) return "";
        /*
        fs::path path = FileSystem::Relative(assetPath, ec);
        fs::path metaPath = GetMetaPath(path, ec);
        AssetMeta metaInfo = GetMetaForAsset(path, ec);
        if (std::visit([](const auto& meta) { return meta.m_type == UNKNOWN; }, metaInfo)) return "";
        */

        if (!ResourceManager::Get().RegisterResource(metaInfo)) return "";

        std::visit([&](auto& meta) {
            meta.m_assetPath = metaAssetPath.string();
            meta.m_sourceTime = fs::last_write_time(assetPath, ec).time_since_epoch().count();
            meta.m_sourceSize = GetSize(assetPath, ec);
            /*
            meta.m_assetPath = path.string();
            meta.m_sourceTime = fs::last_write_time(path, ec).time_since_epoch().count();
            meta.m_sourceSize = GetSize(path, ec);
            */
            meta.m_version = EngineClass::Get().GetEngineVersion();
            Json::Save(metaPath.string().c_str(), meta);
            }, metaInfo);

        /*
        else if (extension == ".mat")
        {
            fs::path finalPath;

            std::ifstream file(path);
            if (file.is_open()) {
                json j = json::parse(file, nullptr, false);
                if (!j.is_discarded() && j.contains("id")) {
                    auto material = std::make_shared<Material>(path.stem().string());
                    j.get_to(*material);
                    finalPath = ModelImporter::SerializeMaterial(material, path.string());
                }
            }
            if (finalPath.empty()) finalPath = path;
            metaInfo.libPath = Relative(fs::absolute(finalPath, ec), ec).string();
            metaInfo.type = MetaType::MATERIAL;
        }
        else return "";
        */

        return metaPath;
    }

    void FileSystem::ImportAssetsIntoLibrary(fs::path path, std::error_code& ec)
    {
        std::vector<FileEntry> entries = ListDirectory(path, ec, { ".meta" });
        if (ec || entries.empty()) return;

        for (auto& entry : entries)
        {
            std::error_code ecE;
            fs::path p = entry.path;
            if (entry.isDir) { ImportAssetsIntoLibrary(p, ecE); continue; }

            const std::string ext = ToLower(p.extension().string());
            if (!IsImportableExtension(ext)) continue;

            // hardcoded exception for shaders TODO: improve this
            if (Shader::shaderExtensions.count(ext)) p.replace_extension(".shader");

            if (HasValidMetaFile(p, ecE))
                ResourceManager::Get().RegisterResource(GetMetaForAsset(p, ecE), false);
            else if (AddMetaFile(p, ecE).empty())
                LOG_WARNING("File ", ToUtf8(p), " not imported to the /Library folder");
        }
    }

    std::error_code FileSystem::CreateDir(const fs::path& path)
    {
        std::error_code ec;
        fs::create_directories(UniqueName(path.parent_path(), path.filename().string()), ec);
        return ec;
    }

    std::error_code FileSystem::Open(const fs::path& path, bool openInExplorer)
    {
        std::error_code ec;
        if (!Exists(path, ec)) return std::make_error_code(std::errc::bad_address);

        if (openInExplorer)
        {
            const std::string dirPath = FileSystem::ToUtf8(GetAbsolute(path, ec));
            std::string command = "explorer.exe /select,\"" + dirPath + "\"";
            std::system(command.c_str());
        }
        else ShellExecute(nullptr, "open", path.string().c_str(), nullptr, nullptr, SW_SHOWNORMAL);

        return ec;
    }

    fs::path FileSystem::SelectAsset()
    {
        fs::path assetPath = "";



        return "";
    }

    std::error_code FileSystem::Rename(const fs::path& path, const fs::path& newName)
    {
        std::error_code ec;
        fs::path newPath = path.parent_path() / newName;
        if (Exists(newPath, ec)) return std::make_error_code(std::errc::file_exists);

        fs::path oldMeta = GetMetaPath(path, ec);
        fs::rename(path, newPath, ec);
        if (ec) return ec;

        if (Exists(oldMeta, ec)) fs::rename(oldMeta, GetMetaPath(newPath, ec), ec);
        return ec;
    }

    std::error_code FileSystem::Delete(const fs::path& path)
    {
        std::error_code ec;
        if (fs::is_directory(path, ec))
        {
            for (const auto& e : fs::recursive_directory_iterator(path, ec))
                if (e.is_regular_file() && e.path().extension() == ".meta") RemoveLibraryData(e.path());
        }
        else
        {
            fs::path meta = GetMetaPath(path, ec);
            if (Exists(meta, ec)) { RemoveLibraryData(meta); fs::remove(meta, ec); }
        }
        fs::remove_all(path, ec);
        return ec;
    }

    std::error_code FileSystem::Copy(const fs::path& origin, const fs::path& destination)
    {
        std::error_code ec;
        if (!Exists(origin, ec)) return std::make_error_code(std::errc::no_such_file_or_directory);
        if (Exists(destination, ec) && fs::equivalent(origin, destination)) return std::make_error_code(std::errc::bad_address);

        fs::copy(origin, destination, fs::copy_options::recursive, ec);
        if (ec) return ec;

        if (fs::is_directory(destination, ec))
        {
            std::vector<fs::path> metas;
            for (const auto& e : fs::recursive_directory_iterator(destination, ec))
                if (e.is_regular_file() && e.path().extension() == ".meta") metas.push_back(e.path());
            for (const auto& m : metas) fs::remove(m, ec);
        }
        return ec;
    }

    std::error_code FileSystem::Cut(const fs::path& origin, const fs::path& destination)
    {
        std::error_code ec;
        if (!Exists(origin, ec)) return std::make_error_code(std::errc::no_such_file_or_directory);
        fs::path oldMeta = GetMetaPath(origin, ec);

        fs::rename(origin, destination, ec);
        if (ec) return ec;

        if (Exists(oldMeta, ec)) fs::rename(oldMeta, GetMetaPath(destination, ec), ec);
        return ec;
    }

    std::error_code FileSystem::NewFile(const fs::path& path, const std::string text) {
        std::error_code ec;

        if (fs::is_directory(path, ec)) return std::make_error_code(std::errc::bad_address);

        fs::create_directories(path.parent_path(), ec);
        if (ec) return ec;

        std::ofstream outfile(path);
        outfile << text.c_str() << std::endl;
        outfile.close();

        return ec;
    }

    bool FileSystem::Exists(const fs::path& path, std::error_code& ec)
    {
        bool exists = fs::exists(path, ec);
        if (ec) return false;
        return exists;
    }

    bool FileSystem::IsFile(const fs::path& path, std::error_code& ec)
    {
        bool isFile = fs::is_regular_file(path, ec);
        if (ec) return false;
        return isFile;
    }

    fs::path FileSystem::GetAbsolute(const fs::path& path, std::error_code& ec)
    {
        return fs::absolute(path, ec);
    }

    uintmax_t FileSystem::GetSize(const fs::path& path, std::error_code& ec)
    {
        return fs::file_size(path, ec);
    }

    fs::path FileSystem::FromUtf8(const std::string& s)
    {
        return fs::u8path(s);
    }

    std::string FileSystem::ToUtf8(const fs::path& p)
    {
        auto s = p.u8string();
        return std::string(s.begin(), s.end());
    }

    std::string FileSystem::ToLower(std::string s)
    {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return s;
    }

    std::string FileSystem::FormatSize(std::uintmax_t bytes)
    {
        static const char* units[] = { "B", "KB", "MB", "GB", "TB" };
        double v = static_cast<double>(bytes);
        int u = 0;
        while (v >= 1024.0 && u < 4) { v /= 1024.0; ++u; }

        char buf[32];
        if (u == 0) std::snprintf(buf, sizeof(buf), "%llu B", static_cast<unsigned long long>(bytes));
        else std::snprintf(buf, sizeof(buf), "%.1f %s", v, units[u]);
        return buf;
    }

    std::string FileSystem::FormatTime(std::time_t t)
    {
        if (t == 0) return "-";

        std::tm tm{};
        if (localtime_s(&tm, &t) != 0) return "-";

        char buf[32];
        std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", &tm);
        return buf;
    }

    std::time_t FileSystem::ToTimeT(fs::file_time_type ft)
    {
        using namespace std::chrono;
        auto& time = ft - fs::file_time_type::clock::now() + system_clock::now();
        auto timePoint = time_point_cast<system_clock::duration>(time);
        return system_clock::to_time_t(timePoint);
    }

    fs::path FileSystem::UniqueName(fs::path folderPath, std::string fileName)
    {
        fs::path path = folderPath / fileName;
        if (!fs::exists(path)) return path.string();

        fs::path name = path.stem();
        fs::path extension = path.extension();

        int i = 0;
        do
        {
            path = folderPath / (name.string() + "(" + std::to_string(++i) + ")" + extension.string());
        } while (fs::exists(path));

        return path;
    }

    std::string FileSystem::SanitizeFileName(std::string name)
    {
        for (char& c : name)
            if (std::string("<>:/\\|?*").find(c) != std::string::npos || (unsigned char)c < 32)
                c = '_';
        while (!name.empty() && (name.back() == '.')) name.pop_back();
        return name.empty() ? "Material" : name;
    }
}