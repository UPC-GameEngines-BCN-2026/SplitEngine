#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace Engine
{
	namespace AudioDecoder
	{
		bool Decode(const std::string& path, std::vector<int16_t>& pcm, uint32_t& sampleRate, uint32_t& channels);
	}
}