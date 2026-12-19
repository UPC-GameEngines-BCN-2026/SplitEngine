#pragma once
#include <filesystem>
#include <Utility/FileSystem.h>

namespace Engine
{
	// Asset interface, every asset that can be seen in the inspector needs
	// to inherit from this
	class IAsset
	{
	public:
		virtual ~IAsset() = default;

		virtual void DrawInspector() {}
		virtual void Save() {}

		const fs::path& GetPath() const { return assetPath; }
		void SetAssetPath(const fs::path& path) { assetPath = path; }

	public:
		fs::path assetPath;
	};
}