#pragma once

#include <unordered_map>
#include <string>

namespace Engine
{
	class ImportableFormat
	{
	public:
		static bool IsImportable(std::string ext) { return formats.find(ext) != formats.end(); }
		static std::string GetImportExtension(std::string ext) { return formats.at(ext); }

	private:
		static const std::unordered_map<std::string, std::string> formats;
	};
}