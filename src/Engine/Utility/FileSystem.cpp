#include "FileSystem.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <Windows.h>
#include <shellapi.h>
#include <iostream>
#include <fstream>
#include <PrintLog/Log.h>
#include <Utility/Json.h>
#include <Geometry/ModelImporter.h>
#include "MetaFiles/Meta.h"
#include "Interfaces/Engine.h"

const fs::path FileSystem::ASSETS_FOLDER_NAME = "Assets";
const fs::path FileSystem::LIBRARY_FOLDER_NAME = "Library";

void FileSystem::SetWorkingDirectory(const char* basePath)
{
    namespace fs = std::filesystem;

    if (!basePath) return;

    fs::path dir = fs::path(basePath);

    for (int i = 0; i < 5; ++i)
    {
        if (fs::exists(dir / "Assets"))
        {
            fs::current_path(dir);
            return;
        }
        if (!dir.has_parent_path() || dir == dir.parent_path()) break;
        dir = dir.parent_path();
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

        if (!ext.count(dirEntry.path().extension())) continue;

        fs::path root = assetsDir;
        if (fromLib) root = LibraryPath(ec);

        Asset asset;
        asset.path = dirEntry.path();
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
	return path.lexically_relative(from.empty() ? BasePath(ec) : from);
}

fs::path FileSystem::AssetsPath(std::error_code& ec)
{
    return fs::current_path(ec) / ASSETS_FOLDER_NAME;
}

fs::path FileSystem::LibraryPath(std::error_code& ec)
{
    return fs::current_path(ec) / LIBRARY_FOLDER_NAME;
}

bool FileSystem::HasValidMetaFile(const fs::path& assetPath, std::error_code& ec) {
    if (assetPath.extension() == ".meta") return false;
    fs::path metaPath = GetMetaPath(assetPath, ec);
    if (!Exists(metaPath, ec)) return false;
    Meta metaInfo = Json::Load<Meta>(metaPath.string().c_str());
    return !metaInfo.libPath.empty() && Exists(metaInfo.libPath, ec) && metaInfo.version == Engine::Get().GetEngineVersion();
}

fs::path FileSystem::GetMetaPath(const fs::path& assetPath, std::error_code& ec) {
    fs::path metaPath = assetPath;
    metaPath.replace_extension(".meta");
    return metaPath;
}

fs::path FileSystem::AddMetaFile(const fs::path& assetPath, std::error_code& ec) {
    fs::path metaPath = GetMetaPath(assetPath, ec);
    std::string extension = assetPath.extension().string();

    Meta metaInfo = Meta();
    metaInfo.version = Engine::Get().GetEngineVersion();

    if (extension == ".meta") return "";
    else if (extension == ".fbx") {
        metaInfo.libPath = Relative(ModelImporter::SerializeModel(assetPath.string()), ec).string();
        metaInfo.type = MetaType::MODEL;
    }
    else if (extension == ".mat") {
        auto mat = MaterialManager::Get().LoadMaterialFromPath(assetPath);
        metaInfo.libPath = Relative(MaterialManager::Get().SaveMaterial(*mat, assetPath), ec).string();
        metaInfo.type = MetaType::MATERIAL;
    }
    else {
        // rest of extensions
    }

    if (metaInfo.libPath.empty()) return "";
    Json::Save(metaPath.string().c_str(), metaInfo);

    return metaPath;
}

void FileSystem::ImportAssetsIntoLibrary(fs::path path, std::error_code& ec) {
    std::vector<FileEntry> entries = ListDirectory(path, ec);
    if (ec || entries.empty()) return;

    for (auto& entry : entries) {
        std::error_code ecE;
        if (entry.isDir)
        {
            ImportAssetsIntoLibrary(entry.path, ecE);
            continue;
        }

        if (!HasValidMetaFile(entry.path, ecE)) AddMetaFile(entry.path, ecE);
        if (ecE) LOG_ERROR("Error importing %s to the /Library folder: %s", ToUtf8(entry.path), ecE.message());
    }
}

std::error_code FileSystem::CreateDir(const fs::path& path)
{
    std::error_code ec;
    fs::path newPath = path;
    int i = 0;
    std::string newName;
    while (Exists(newPath, ec)) {
        newName = newPath.filename().string() + " (" + std::to_string(++i) + ")";
        newPath.replace_extension(newName);
    }
    ec.clear();
    fs::create_directories(newPath, ec);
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
    fs::rename(path, newPath, ec);

    if (HasValidMetaFile(path, ec)) {
        fs::path metaPath = GetMetaPath(path, ec);
        fs::path newMetaPath = metaPath.parent_path() / newName;
        fs::rename(metaPath, newMetaPath, ec);
    }

    return ec;

}

std::error_code FileSystem::Delete(const fs::path& path)
{
    std::error_code ec;
    if (HasValidMetaFile(path, ec)) {
        fs::path metaPath = GetMetaPath(path, ec);
        Meta metaInfo = Json::Load<Meta>(metaPath.string().c_str());
        fs::remove_all(metaInfo.libPath, ec);
        fs::remove_all(metaPath, ec);
    }
    fs::remove_all(path, ec);
    return ec;
}

std::error_code FileSystem::Copy(const fs::path& origin, const fs::path& destination)
{
    std::error_code ec;
    if (!Exists(origin, ec)) return std::make_error_code(std::errc::bad_address);
    if (Exists(destination, ec) && fs::equivalent(origin, destination)) return std::make_error_code(std::errc::bad_address);
    std::ifstream src(origin, std::ios::binary);
    if (!src.good()) return std::make_error_code(std::errc::io_error);
    std::ofstream dst(destination, std::ios::binary);
    dst << src.rdbuf();
    if (!dst.good()) ec = std::make_error_code(std::errc::io_error);
    src.close();
    dst.close();

    if (HasValidMetaFile(origin, ec)) {
        fs::path metaPath = GetMetaPath(origin, ec);
        fs::path metaDest = GetMetaPath(destination, ec);
        std::ifstream srcMeta(metaPath, std::ios::binary);
        if (!srcMeta.good()) return std::make_error_code(std::errc::io_error);
        std::ofstream dstMeta(metaDest, std::ios::binary);
        dstMeta << srcMeta.rdbuf();
        if (!dstMeta.good()) ec = std::make_error_code(std::errc::io_error);
        srcMeta.close();
        dstMeta.close();
    }

    return ec;
}

std::error_code FileSystem::Cut(const fs::path& origin, const fs::path& destination)
{
    std::error_code ec;
    ec = Copy(origin, destination);
    if (ec) return ec;
    ec = Delete(origin);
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