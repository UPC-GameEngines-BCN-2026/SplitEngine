#include "UIWidgets.h"

#include "Utility/FileSystem.h"

void UIWidgets::AssetsSelector(std::string& ext, std::function<void(fs::path&)> action)
{
	std::error_code ec;
	FileSystem::GetAssetsByExtension(ext, ec);

	//show selector
	//if selected -> action(path)
}
