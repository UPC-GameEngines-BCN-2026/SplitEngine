#pragma once

#include <glad/glad.h>
#include <Utility/FileSystem.h>
#include <string>
#include <vector>
#include <deque>
#include <unordered_map>
#include <unordered_set>
#include <initializer_list>
#include <thread>
#include <mutex>
#include <condition_variable>

namespace Editor
{
    using namespace Engine;

    struct IconTexture
    {
        GLuint textureId = 0;
        int width = 0;
        int height = 0;
    };

    class EditorIcons
    {
    public:
        static EditorIcons& Get()
        {
            static EditorIcons instance;
            return instance;
        }

        ~EditorIcons();

        IconTexture GetIcon(const Engine::FileEntry& entry);
        IconTexture GetThumbnail(const fs::path& path);

        void Invalidate(const fs::path& path);
        void ClearThumbnails();
        void Update();

    private:
        EditorIcons() = default;
        EditorIcons(const EditorIcons&) = delete;
        EditorIcons& operator=(const EditorIcons&) = delete;

        struct ThumbnailJob
        {
            std::string key;
            fs::path path;
            unsigned generation = 0;
        };

        struct ThumbnailResult
        {
            std::string key;
            std::vector<unsigned char> pixels;
            int width = 0;
            int height = 0;
            unsigned generation = 0;
        };

        void EnsureLoaded();
        IconTexture Find(const std::string& iconName);
        void Register(const char* iconName, std::initializer_list<const char*> extensions);

        static IconTexture LoadTexture(const fs::path& path);
        static IconTexture UploadTexture(const unsigned char* rgba, int width, int height);
        static bool DecodeThumbnail(const fs::path& path, std::vector<unsigned char>& out, int& width, int& height);

        void StartWorker();
        void WorkerLoop();
        void Discard(GLuint id);

    private:
        bool loaded = false;
        std::unordered_map<std::string, IconTexture> icons;
        std::unordered_map<std::string, std::string> extensionToIcon;

        std::unordered_map<std::string, IconTexture> thumbnails;
        std::unordered_set<std::string> requested;
        std::vector<GLuint> garbage;
        unsigned generation = 0;

        std::thread worker;
        std::mutex mutex;
        std::condition_variable condition;
        std::deque<ThumbnailJob> jobs;
        std::deque<ThumbnailResult> results;
        bool quit = false;
    };
}