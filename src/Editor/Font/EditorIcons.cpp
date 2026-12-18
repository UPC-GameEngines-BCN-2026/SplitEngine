#define STB_IMAGE_IMPLEMENTATION

#include "EditorIcons.h"
#include <stb_image.h>
#include <algorithm>

using FileSystem = Engine::FileSystem;

namespace Editor
{
    namespace
    {
        constexpr int thumbnailSize = 256;
        constexpr int maxUploadsPerFrame = 2;
        constexpr size_t maxCachedThumbnails = 512;

        void BoxDownscale(const unsigned char* src, int sw, int sh, std::vector<unsigned char>& dst, int dw, int dh)
        {
            dst.resize(static_cast<size_t>(dw) * dh * 4);

            for (int y = 0; y < dh; ++y)
            {
                const int y0 = y * sh / dh;
                const int y1 = std::max(y0 + 1, (y + 1) * sh / dh);

                for (int x = 0; x < dw; ++x)
                {
                    const int x0 = x * sw / dw;
                    const int x1 = std::max(x0 + 1, (x + 1) * sw / dw);

                    unsigned sum[4] = { 0, 0, 0, 0 };
                    for (int yy = y0; yy < y1; ++yy)
                    {
                        const unsigned char* p = src + (static_cast<size_t>(yy) * sw + x0) * 4;
                        for (int xx = x0; xx < x1; ++xx, p += 4)
                        {
                            sum[0] += p[0]; sum[1] += p[1]; sum[2] += p[2]; sum[3] += p[3];
                        }
                    }

                    const unsigned n = static_cast<unsigned>((y1 - y0) * (x1 - x0));
                    unsigned char* out = &dst[(static_cast<size_t>(y) * dw + x) * 4];
                    out[0] = static_cast<unsigned char>(sum[0] / n);
                    out[1] = static_cast<unsigned char>(sum[1] / n);
                    out[2] = static_cast<unsigned char>(sum[2] / n);
                    out[3] = static_cast<unsigned char>(sum[3] / n);
                }
            }
        }
    }

    Editor::EditorIcons::~EditorIcons()
    {
        {
            std::lock_guard<std::mutex> lock(mutex);
            quit = true;
        }
        condition.notify_all();
        if (worker.joinable()) worker.join();
    }

    Editor::IconTexture Editor::EditorIcons::GetIcon(const Engine::FileEntry& entry)
    {
        EnsureLoaded();
        if (entry.isDir) return Find("folder");

        auto it = extensionToIcon.find(FileSystem::ToLower(entry.path.extension().string()));
        return Find(it != extensionToIcon.end() ? it->second : "file");
    }

    void Editor::EditorIcons::EnsureLoaded()
    {
        if (loaded) return;
        loaded = true;

        Register("image", { ".png", ".jpg", ".jpeg", ".bmp", ".tga", ".gif", ".psd", ".dds", ".webp", ".set" });
        Register("model", { ".fbx", ".obj", ".sem" });
        Register("audio", { ".mp3", ".wav", ".ogg", ".m4a" });
        Register("video", { ".mp4", ".mkv" });
        Register("script", { ".cs", ".cpp", ".h", ".hpp", ".c", ".js" });
        Register("shader", { ".vert", ".frag", ".shader" });
        Register("scene", { ".scene" });
        Register("material", { ".mat" });
        Register("text", { ".txt", ".md", ".log", ".pdf", ".doc", ".docx" });
        Register("data", { ".json", ".xml", ".yaml", ".yml", ".csv", ".ini", ".bin", ".dat" });
        Register("archive", { ".zip", ".7z", ".rar", ".tar", ".gz" });
        Register("font", { ".ttf", ".otf" });

        std::error_code ec;
        fs::path folder = FileSystem::BasePath(ec) / FileSystem::ASSETS_FOLDER_NAME / "Primitives" / "2D" / "Icons";
        for (fs::directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec))
        {
            if (!it->is_regular_file(ec)) continue;
            if (FileSystem::ToLower(it->path().extension().string()) != ".png") continue;

            IconTexture tex = LoadTexture(it->path());
            if (tex.textureId) icons[it->path().stem().string()] = tex;
        }
    }

    Editor::IconTexture Editor::EditorIcons::Find(const std::string& iconName)
    {
        auto it = icons.find(iconName);
        if (it != icons.end()) return it->second;

        auto fallback = icons.find("file");
        return fallback != icons.end() ? fallback->second : IconTexture{};
    }

    void Editor::EditorIcons::Register(const char* iconName, std::initializer_list<const char*> extensions)
    {
        for (const char* e : extensions) extensionToIcon[e] = iconName;
    }

    Editor::IconTexture Editor::EditorIcons::UploadTexture(const unsigned char* rgba, int width, int height)
    {
        GLint previous = 0;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous);

        GLuint tex = 0;
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);

        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previous));
        return { tex, width, height };
    }

    Editor::IconTexture Editor::EditorIcons::LoadTexture(const fs::path& path)
    {
        int w = 0, h = 0, channels = 0;
        stbi_uc* data = stbi_load(FileSystem::ToUtf8(path).c_str(), &w, &h, &channels, 4);
        if (!data) return {};

        IconTexture tex = UploadTexture(data, w, h);
        stbi_image_free(data);
        return tex;
    }

    Editor::IconTexture Editor::EditorIcons::GetThumbnail(const fs::path& path)
    {
        static const char* thumbnailable[] = { ".png", ".jpg", ".jpeg", ".bmp", ".tga", ".gif", ".psd" };

        const std::string ext = FileSystem::ToLower(path.extension().string());
        if (std::none_of(std::begin(thumbnailable), std::end(thumbnailable), [&](const char* e) { return ext == e; }))
            return {};

        const std::string key = FileSystem::ToUtf8(path);

        auto it = thumbnails.find(key);
        if (it != thumbnails.end()) return it->second;

        if (thumbnails.size() > maxCachedThumbnails) ClearThumbnails();

        if (requested.insert(key).second)
        {
            StartWorker();
            std::lock_guard<std::mutex> lock(mutex);
            jobs.push_back({ key, path, generation });
            condition.notify_one();
        }

        return {};
    }

    bool Editor::EditorIcons::DecodeThumbnail(const fs::path& path, std::vector<unsigned char>& out, int& outW, int& outH)
    {
        std::error_code ec;
        const auto bytes = fs::file_size(path, ec);
        if (ec || bytes > 64ull * 1024 * 1024) return false;

        int w = 0, h = 0, channels = 0;
        stbi_uc* data = stbi_load(FileSystem::ToUtf8(path).c_str(), &w, &h, &channels, 4);
        if (!data) return false;

        const int maxSide = std::max(w, h);
        if (maxSide <= thumbnailSize)
        {
            out.assign(data, data + static_cast<size_t>(w) * h * 4);
            outW = w;
            outH = h;
        }
        else
        {
            outW = std::max(1, w * thumbnailSize / maxSide);
            outH = std::max(1, h * thumbnailSize / maxSide);
            BoxDownscale(data, w, h, out, outW, outH);
        }

        stbi_image_free(data);
        return true;
    }

    void Editor::EditorIcons::StartWorker()
    {
        if (!worker.joinable())
            worker = std::thread(&EditorIcons::WorkerLoop, this);
    }

    void Editor::EditorIcons::WorkerLoop()
    {
        while (true)
        {
            ThumbnailJob job;
            {
                std::unique_lock<std::mutex> lock(mutex);
                condition.wait(lock, [this] { return quit || !jobs.empty(); });
                if (quit) return;

                job = std::move(jobs.front());
                jobs.pop_front();
            }

            ThumbnailResult result;
            result.key = std::move(job.key);
            result.generation = job.generation;
            if (!DecodeThumbnail(job.path, result.pixels, result.width, result.height))
                result.pixels.clear();

            std::lock_guard<std::mutex> lock(mutex);
            results.push_back(std::move(result));
        }
    }

    void Editor::EditorIcons::Update()
    {
        if (!garbage.empty())
        {
            glDeleteTextures(static_cast<GLsizei>(garbage.size()), garbage.data());
            garbage.clear();
        }

        std::vector<ThumbnailResult> ready;
        {
            std::lock_guard<std::mutex> lock(mutex);
            for (int i = 0; i < maxUploadsPerFrame && !results.empty(); ++i)
            {
                ready.push_back(std::move(results.front()));
                results.pop_front();
            }
        }

        for (auto& r : ready)
        {
            if (r.generation != generation) continue;
            thumbnails[r.key] = r.pixels.empty() ? IconTexture{} : UploadTexture(r.pixels.data(), r.width, r.height);
        }
    }

    void Editor::EditorIcons::Discard(GLuint id)
    {
        if (id) garbage.push_back(id);
    }

    void Editor::EditorIcons::Invalidate(const fs::path& path)
    {
        const std::string key = FileSystem::ToUtf8(path);
        auto it = thumbnails.find(key);
        if (it != thumbnails.end())
        {
            Discard(it->second.textureId);
            thumbnails.erase(it);
        }
        requested.erase(key);
    }

    void Editor::EditorIcons::ClearThumbnails()
    {
        std::lock_guard<std::mutex> lock(mutex);
        jobs.clear();
        results.clear();
        ++generation;

        for (auto& [key, tex] : thumbnails) Discard(tex.textureId);
        thumbnails.clear();
        requested.clear();
    }
}