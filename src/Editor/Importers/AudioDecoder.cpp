#include "AudioDecoder.h"
#include <algorithm>
#include <cstdlib>
#include "Utility/FileSystem.h"

#define DR_WAV_IMPLEMENTATION
#include "dr_wav.h"
#include "stb_vorbis.c"

namespace Engine
{
    bool AudioDecoder::Decode(const std::string& path, std::vector<int16_t>& pcm, uint32_t& sampleRate, uint32_t& channels)
    {
        std::string ext = fs::path(path).extension().string();
        for (char& c : ext) c = std::tolower(c);

        if (ext == ".wav")
        {
            unsigned int ch, sr;
            drwav_uint64 frames;
            int16_t* data = drwav_open_file_and_read_pcm_frames_s16(path.c_str(), &ch, &sr, &frames, nullptr);
            if (!data) return false;
            pcm.assign(data, data + frames * ch);
            drwav_free(data, nullptr);
            sampleRate = sr;
            channels = ch;
            return !pcm.empty();
        }
        if (ext == ".ogg")
        {
            int ch, sr;
            short* data = nullptr;
            int frames = stb_vorbis_decode_filename(path.c_str(), &ch, &sr, &data);
            if (frames <= 0 || !data) return false;
            pcm.assign(data, data + size_t(frames) * ch);
            free(data);
            sampleRate = sr;
            channels = ch;
            return true;
        }
        return false;
    }
}