#pragma once
#include <string>
#include <Audio/AudioClip.h>
#include <Utility/MetaFiles/AudioMeta.h>

namespace Editor
{
	using namespace Engine;

	class AudioImporter
	{
	public:
		static bool LoadFromFile(const std::string& path, const AudioMeta& settings, AudioClip& clip);
		static std::string Serialize(const std::string& assetPath, UID guid, const AudioMeta& settings = {});
	};
}
