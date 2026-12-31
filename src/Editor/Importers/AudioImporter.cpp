#include "AudioImporter.h"
#include <Utility/FileSystem.h>
#include "AudioDecoder.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace Editor
{
    namespace
    {
        constexpr long MAX_INT_16 = std::numeric_limits<int16_t>::max();
        constexpr long MIN_INT_16 = std::numeric_limits<int16_t>::min();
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
    bool AudioImporter::LoadFromFile(const std::string& path, const AudioMeta& settings, AudioClip& clip)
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

        clip.SetData(std::move(pcm), sampleRate, channels);
        return true;
    }

	std::string AudioImporter::Serialize(const std::string& assetPath, UID guid, const AudioMeta& settings)
	{
		std::error_code ec;
		fs::path p(assetPath);

		auto clip = std::make_shared<AudioClip>(p.stem().string(), assetPath);
		if (!clip->LoadFromFile(assetPath, settings)) return "";

		fs::path library = FileSystem::LibraryPath(ec);
		if (ec) return "";

		fs::path directory = library / std::to_string(guid);
		fs::remove_all(directory, ec);
		FileSystem::CrateDirIfNotExists(directory, ec);
		if (ec) return "";

		fs::path libPath = directory / p.filename().replace_extension(".audio");

		if (clip->SaveBinary(libPath.string().c_str())) return libPath.string();
		else return "";
	}
}
