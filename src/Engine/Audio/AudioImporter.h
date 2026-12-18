#pragma once

#include "AudioClip.h"
#include "Utility/MetaFiles/AudioMeta.h"

namespace Engine
{
	class AudioImporter
	{
	public:
		static std::string Serialize(const std::string& assetPath, UID guid, const AudioMeta& settings = {});
		static std::shared_ptr<AudioClip> Deserialize(const std::string& libPath);
	};
}