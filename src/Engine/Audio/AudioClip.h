#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "Resources/Resource.h"
#include "Utility/MetaFiles/AudioMeta.h"
#include <unordered_set>
#include <functional>
#include "Utility/FileSystem.h"

namespace Engine
{
    class AudioClip : public Resource
    {
    public:
        AudioClip(std::string name, std::string path) : Resource(name, path) {}
        AudioClip& operator=(const AudioClip&) = delete;

        void Release() override;
        void UpdateFrom(const AudioClip& other);

        bool SaveBinary(const std::string& path) const;
        bool LoadBinary(const std::string& path);

        using Loader = std::function<bool(const std::string&, const AudioMeta&, AudioClip&)>;
        static void SetLoader(Loader loader) { s_loader = std::move(loader); }
        bool LoadFromFile(const std::string& path, const AudioMeta& settings) { return s_loader && s_loader(path, settings, *this); }
        void SetData(std::vector<int16_t> pcm, uint32_t sampleRate, uint32_t channels);

        const int16_t* GetData() const { return m_pcm.data(); }
        size_t GetSizeInBytes() const { return m_pcm.size() * sizeof(int16_t); }
        uint32_t GetSampleRate() const { return m_sampleRate; }
        uint32_t GetChannels() const { return m_channels; }
        uint64_t GetFrameCount() const { return m_frames; }
        float GetDuration() const { return m_sampleRate ? float(m_frames) / m_sampleRate : 0.f; }
        bool IsMono() const { return m_channels == 1; }
        bool IsLoaded() const { return !m_pcm.empty(); }

        void GetWaveform(size_t bins, std::vector<float>& mins, std::vector<float>& maxs) const;

        const static std::unordered_set<fs::path> audioExtensions;

    private:
        std::vector<int16_t> m_pcm;
        uint32_t m_sampleRate = 0;
        uint32_t m_channels = 0;
        uint64_t m_frames = 0;
        inline static Loader s_loader;
    };

}