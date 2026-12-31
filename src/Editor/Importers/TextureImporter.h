#pragma once
#include <string>
#include <vector>
#include <Components/SubComponents/Texture.h>

namespace Editor
{
	using namespace Engine;

	class TextureImporter
	{
	public:
		static bool DecodeImage(const std::string& path, const TextureMeta& settings, std::vector<unsigned char>& pixels, int& width, int& height);
		static std::string SerializeTexture(const std::string& path, const UID& guid, TextureMeta settings);
	};
}
