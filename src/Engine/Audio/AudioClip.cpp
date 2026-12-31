#include "AudioClip.h"
#include <fstream>
#include "Utility/Binary.h"
#include <algorithm>
#include <cmath>

namespace Engine
{
    const std::unordered_set<fs::path> AudioClip::audioExtensions = { ".wav", ".ogg" };

    constexpr long MAX_INT_16 = std::numeric_limits<int16_t>::max();  //  32767
    constexpr long MIN_INT_16 = std::numeric_limits<int16_t>::min();  // -32768

    void AudioClip::Release()
    {
        std::vector<int16_t>().swap(m_pcm);
        m_sampleRate = 0;
        m_channels = 0;
        m_frames = 0;
    }

    void AudioClip::UpdateFrom(const AudioClip& other)
    {
        m_pcm = other.m_pcm;
        m_sampleRate = other.m_sampleRate;
        m_channels = other.m_channels;
        m_frames = other.m_frames;
    }

    namespace
    {
        constexpr uint32_t kAudioMagic = 0x43445541; // "AUDC"
        constexpr uint32_t kAudioVersion = 1;
    }

    bool AudioClip::SaveBinary(const std::string& path) const
    {
        std::ofstream f(path, std::ios::binary | std::ios::trunc);
        if (!f) return false;

        const uint64_t sampleCount = m_pcm.size();

        return Binary::Write(f, kAudioMagic)
            && Binary::Write(f, kAudioVersion)
            && Binary::Write(f, m_sampleRate)
            && Binary::Write(f, m_channels)
            && Binary::Write(f, m_frames)
            && Binary::Write(f, sampleCount)
            && Binary::WriteArray(f, m_pcm.data(), m_pcm.size());
    }

    bool AudioClip::LoadBinary(const std::string& path)
    {
        std::ifstream f(path, std::ios::binary);
        if (!f) return false;

        uint32_t magic = 0, version = 0, sampleRate = 0, channels = 0;
        uint64_t frames = 0, sampleCount = 0;

        if (!Binary::Read(f, magic) || magic != kAudioMagic)     return false;
        if (!Binary::Read(f, version) || version != kAudioVersion) return false;
        if (!Binary::Read(f, sampleRate)) return false;
        if (!Binary::Read(f, channels))   return false;
        if (!Binary::Read(f, frames))     return false;
        if (!Binary::Read(f, sampleCount)) return false;

        if (channels == 0 || sampleCount != frames * channels) return false;

        std::vector<int16_t> pcm(sampleCount);
        if (!Binary::ReadArray(f, pcm.data(), pcm.size())) return false;

        m_pcm = std::move(pcm);
        m_sampleRate = sampleRate;
        m_channels = channels;
        m_frames = frames;
        return true;
    }


    void AudioClip::SetData(std::vector<int16_t> pcm, uint32_t sampleRate, uint32_t channels)
    {
        m_pcm = std::move(pcm);
        m_sampleRate = sampleRate;
        m_channels = channels;
        m_frames = channels ? m_pcm.size() / channels : 0;
    }


    void AudioClip::GetWaveform(size_t bins, std::vector<float>& mins, std::vector<float>& maxs) const
    {
        mins.assign(bins, 0.f);
        maxs.assign(bins, 0.f);
        if (m_frames == 0 || m_channels == 0 || bins == 0) return;

        for (size_t b = 0; b < bins; ++b)
        {
            const uint64_t f0 = uint64_t(b) * m_frames / bins;
            const uint64_t f1 = std::max<uint64_t>(f0 + 1, uint64_t(b + 1) * m_frames / bins);

            int16_t lo = 0, hi = 0;
            for (uint64_t f = f0; f < f1 && f < m_frames; ++f) {
                for (uint32_t c = 0; c < m_channels; ++c) {
                    const int16_t v = m_pcm[f * m_channels + c];
                    lo = std::min(lo, v);
                    hi = std::max(hi, v);
                }
            }

            mins[b] = lo / -float(MIN_INT_16);
            maxs[b] = hi / float(MAX_INT_16);
        }
    }
}