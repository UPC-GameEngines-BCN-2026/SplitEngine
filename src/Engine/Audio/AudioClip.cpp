#include "AudioClip.h"
#include <fstream>
#include "Utility/Binary.h"
#include "AudioDecoder.h"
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

    namespace
    {
        float DbToLinear(float db) { return std::pow(10.f, db / 20.f); }

        void DownmixToMono(std::vector<int16_t>& pcm, uint32_t ch)
        {
            const size_t frames = pcm.size() / ch;
            std::vector<int16_t> mono(frames);
            for (size_t f = 0; f < frames; ++f)
            {
                int32_t sum = 0;
                for (uint32_t c = 0; c < ch; ++c) sum += pcm[f * ch + c];
                mono[f] = int16_t(sum / int32_t(ch));
            }
            pcm = std::move(mono);
        }

        void TrimSilence(std::vector<int16_t>& pcm, uint32_t ch, int threshold)
        {
            const size_t frames = pcm.size() / ch;
            auto loud = [&](size_t f) {
                for (uint32_t c = 0; c < ch; ++c) if (std::abs(int(pcm[f * ch + c])) > threshold) return true;
                return false;
                };

            size_t first = 0;
            while (first < frames && !loud(first)) ++first;
            if (first == frames) return;

            size_t last = frames - 1;
            while (last > first && !loud(last)) --last;

            pcm = std::vector<int16_t>(pcm.begin() + first * ch, pcm.begin() + (last + 1) * ch);
        }

        void Resample(std::vector<int16_t>& pcm, uint32_t ch, uint32_t srcRate, uint32_t dstRate)
        {
            const size_t srcFrames = pcm.size() / ch;
            const size_t dstFrames = size_t(uint64_t(srcFrames) * dstRate / srcRate);
            if (srcFrames < 2 || dstFrames == 0) return;

            std::vector<int16_t> out(dstFrames * ch);
            const double step = double(srcRate) / double(dstRate);

            for (size_t i = 0; i < dstFrames; ++i)
            {
                const double pos = i * step;
                const size_t i0 = std::min(size_t(pos), srcFrames - 1);
                const size_t i1 = std::min(i0 + 1, srcFrames - 1);
                const float t = float(pos - double(i0));
                for (uint32_t c = 0; c < ch; ++c)
                {
                    const float a = pcm[i0 * ch + c];
                    const float b = pcm[i1 * ch + c];
                    out[i * ch + c] = int16_t(a + (b - a) * t);
                }
            }
            pcm = std::move(out);
        }

        void ApplyGain(std::vector<int16_t>& pcm, const AudioMeta& s)
        {
            float gain = DbToLinear(s.m_gainDb);

            if (s.m_normalize)
            {
                int peak = 0;
                for (int16_t v : pcm) peak = std::max(peak, std::abs(int(v)));
                if (peak > 0) gain *= (DbToLinear(s.m_normalizeTargetDb) * float(MAX_INT_16)) / float(peak);
            }

            if (gain == 1.f) return;
            for (int16_t& v : pcm) v = int16_t(std::clamp(std::lround(v * gain), MIN_INT_16, MAX_INT_16));
        }
    }

    bool AudioClip::LoadFromFile(const std::string& path, const AudioMeta& settings)
    {
        std::vector<int16_t> pcm;
        uint32_t sampleRate = 0, channels = 0;

        if (!AudioDecoder::Decode(path, pcm, sampleRate, channels) || channels == 0) return false;

        if (settings.m_forceMono && channels > 1)
        {
            DownmixToMono(pcm, channels);
            channels = 1;
        }

        if (settings.m_trimSilence) TrimSilence(pcm, channels, int(DbToLinear(settings.m_trimThresholdDb) * float(MAX_INT_16)));

        if (settings.m_targetSampleRate != 0 && settings.m_targetSampleRate != sampleRate)
        {
            Resample(pcm, channels, sampleRate, settings.m_targetSampleRate);
            sampleRate = settings.m_targetSampleRate;
        }

        ApplyGain(pcm, settings);

        if (pcm.empty()) return false;

        m_pcm = std::move(pcm);
        m_sampleRate = sampleRate;
        m_channels = channels;
        m_frames = m_pcm.size() / channels;
        return true;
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