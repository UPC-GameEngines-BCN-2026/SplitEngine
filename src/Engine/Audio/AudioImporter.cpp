#include "AudioImporter.h"
#include "Utility/FileSystem.h"

namespace Engine
{
	std::string AudioImporter::Serialize(const std::string& assetPath, UID guid, const AudioMeta& settings)
	{
		std::error_code ec;
		fs::path p(assetPath);

		auto& clip = std::make_shared<AudioClip>(p.stem().string(), assetPath);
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

	std::shared_ptr<AudioClip> AudioImporter::Deserialize(const std::string& libPath)
	{
		auto& clip = std::make_shared<AudioClip>(fs::path(libPath).stem().string(), libPath);
		if (clip->LoadBinary(libPath)) return clip;
		else return nullptr;
	}
}