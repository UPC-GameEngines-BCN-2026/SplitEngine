#pragma once

#include <cstdint>
#include <ctime>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

namespace fs = std::filesystem;

enum class SortColumn
{
    Name = 0,
    Size = 1,
    Modified = 2
};

struct FileEntry
{
    std::string    name;
    fs::path       path;
    bool           isDir    = false;
    std::uintmax_t size     = 0;
    std::time_t    modified = 0;
};

struct FilterOptions
{
    std::string              text;
    std::vector<std::string> extensions;
    bool                     showHidden = false;
};

class FileSystem
{
public:
    static FileSystem& Get()
    {
        static FileSystem instance;
        return instance;
    }

    fs::path Resolve(const fs::path& path, std::error_code& ec) const;

    fs::path ParentOf(const fs::path& path) const;

    std::vector<FileEntry> ListDirectory(const fs::path& directory, std::error_code& ec) const;

    void Sort(std::vector<FileEntry>& entries, SortColumn column, bool ascending) const;

    std::vector<int> Filter(const std::vector<FileEntry>& entries, const FilterOptions& options) const;

    static fs::path FromUtf8(const std::string& s);
    static std::string ToUtf8(const fs::path& p);
    static std::string ToLower(std::string s);
    static std::string FormatSize(std::uintmax_t bytes);
    static std::string FormatTime(std::time_t t);
    static std::time_t ToTimeT(fs::file_time_type ft);

private:
    FileSystem() = default;
};
