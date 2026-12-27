#pragma once

#include <cstdint>
#include <ctime>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>
#include <unordered_set>
#include <Utility/ID.h>
#include "Utility/MetaFiles/AssetMeta.h"

namespace Engine
{
    namespace fs = std::filesystem;

    enum class SortColumn
    {
        Name,
        Size,
        Modified
    };

    struct FileEntry
    {
        std::string name;
        fs::path path;
        bool isDir = false;
        std::uintmax_t size = 0;
        std::time_t modified = 0;
    };

    struct FilterOptions
    {
        std::string text;
        std::vector<std::string> extensions;
        bool showHidden = false;
    };

    struct Asset {
        UID id;
        fs::path path;
        fs::path relative;
        std::string name;
        bool readError = false;
    };

    class FileSystem
    {
    public:

        static void SetWorkingDirectory(const char* basePath);

        static std::vector<Asset> GetAssetsByExtension(const std::unordered_set<fs::path>& ext, std::error_code& ec, bool showExtension, const fs::path& path = "", bool fromLib = false);

        static fs::path CrateAssetsIfNotExists(std::error_code& ec);

        static fs::path CrateLibraryIfNotExists(std::error_code& ec);

        static fs::path CrateDirIfNotExists(const fs::path& path, std::error_code& ec);

        static fs::path Resolve(const fs::path& path, std::error_code& ec);

        static fs::path ParentOf(const fs::path& path);

        static std::vector<FileEntry> ListDirectory(const fs::path& directory, std::error_code& ec, const std::unordered_set<fs::path>& excludedExtensions = {});

        static void Sort(std::vector<FileEntry>& entries, SortColumn column, bool ascending);

        static std::vector<int> Filter(const std::vector<FileEntry>& entries, const FilterOptions& options);

        static fs::path BasePath(std::error_code& ec);

        static fs::path Relative(fs::path path, std::error_code& ec, fs::path from = "");

        static fs::path AssetsPath(std::error_code& ec);

        static fs::path LibraryPath(std::error_code& ec);

        static bool HasValidMetaFile(const fs::path& assetPath, std::error_code& ec);

        static fs::path GetMetaPath(const fs::path& assetPath, std::error_code& ec);

        static AssetMeta FileSystem::GetMetaForAsset(const fs::path& assetPath, std::error_code& ec);

        static fs::path AddMetaFile(const fs::path& assetPath, std::error_code& ec);

        static void ImportAssetsIntoLibrary(fs::path path, std::error_code& ec);

        static fs::path SelectAsset();

        static std::error_code CreateDir(const fs::path& path);

        static std::error_code Open(const fs::path& path, bool openInExplorer);

        static std::error_code Rename(const fs::path& path, const fs::path& newName);

        static std::error_code Delete(const fs::path& path);

        static std::error_code Copy(const fs::path& origin, const fs::path& destination);

        static std::error_code Cut(const fs::path& origin, const fs::path& destination);
        
        static std::error_code NewFile(const fs::path& path, const std::string text);

        static bool Exists(const fs::path& path, std::error_code& ec);

        static bool IsFile(const fs::path& path, std::error_code& ec);

        static fs::path GetAbsolute(const fs::path& path, std::error_code& ec);

        static uintmax_t GetSize(const fs::path& path, std::error_code& ec);

        static fs::path FromUtf8(const std::string& s);

        static std::string ToUtf8(const fs::path& p);

        static std::string ToLower(std::string s);

        static std::string FormatSize(std::uintmax_t bytes);

        static std::string FormatTime(std::time_t t);

        static std::time_t ToTimeT(fs::file_time_type ft);

        static fs::path UniqueName(fs::path folderPath, std::string fileName);

        static std::string SanitizeFileName(std::string name);

        static fs::path MeshFolderFor(const fs::path& fbx);

        static std::string ToProjectPath(const fs::path& path);

        static std::string ToAssetsRelative(const std::string& path);

        static std::string FromAssetsRelative(const std::string& path);

        static const fs::path ASSETS_FOLDER_NAME;
        static const fs::path LIBRARY_FOLDER_NAME;

    private:
        FileSystem() = default;
    };
}