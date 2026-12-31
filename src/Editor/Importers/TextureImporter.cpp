#include "TextureImporter.h"
#include <fstream>
#include <IL/il.h>
#include <IL/ilu.h>
#include <Geometry/LibraryFormat.h>
#include <PrintLog/Log.h>
#include <Utility/Binary.h>
#include <Utility/FileSystem.h>

namespace Editor
{
	bool TextureImporter::DecodeImage(const std::string& filePath, const TextureMeta& settings, std::vector<unsigned char>& pixels, int& width, int& height)
	{
		ILuint ImgId = 0;
		ilGenImages(1, &ImgId);
		ilBindImage(ImgId);

		bool image = ilLoadImage(filePath.c_str()) && ilConvertImage(IL_RGBA, IL_UNSIGNED_BYTE);
		if (!image)
		{
			LOG_ERROR("Could not load/convert texture: ", filePath);
			ilDeleteImages(1, &ImgId);
			return false;
		}

		if (settings.flipVertical || FileSystem::ToLower(fs::path(filePath).extension().string()) == ".tga") iluFlipImage();
		if (settings.flipHorizontal) iluMirror();

		width = ilGetInteger(IL_IMAGE_WIDTH);
		height = ilGetInteger(IL_IMAGE_HEIGHT);

		const unsigned char* data = ilGetData();
		pixels.assign(data, data + static_cast<size_t>(width) * height * 4);

		ilDeleteImages(1, &ImgId);
		return true;
	}

	std::string TextureImporter::SerializeTexture(const std::string& path, const UID& guid, TextureMeta settings) {
		std::vector<unsigned char> pixels;
		int w = 0, h = 0;
		if (!DecodeImage(path, settings, pixels, w, h)) return "";
		if (w <= 0 || h <= 0 || w > 65535 || h > 65535) return "";

		std::error_code ec;
		fs::path library = FileSystem::LibraryPath(ec);
		if (ec) return "";

		fs::path directory = library / std::to_string(guid);
		FileSystem::CrateDirIfNotExists(directory, ec);
		if (ec) return "";

		fs::path filename = fs::path(path).filename();
		filename.replace_extension(".tex");
		fs::path newPath = directory / filename;
		fs::path tmpPath = newPath;
		tmpPath += ".tmp";

		TextureHeader header;
		header.width = static_cast<uint16_t>(w);
		header.height = static_cast<uint16_t>(h);
		header.channels = 4;
		header.wrap = static_cast<uint8_t>(settings.Wrap);
		header.filter = static_cast<uint8_t>(settings.Filter);
		header.generateMipmaps = settings.generateMipmaps ? 1 : 0;

		std::ofstream file(tmpPath, std::ios::binary);
		if (!file.is_open()) return "";
		if (!Binary::Write(file, header)) return "";
		if (!Binary::WriteArray(file, pixels.data(), pixels.size())) return "";

		file.close();
		if (file.fail()) return "";

		fs::rename(tmpPath, newPath, ec);
		if (ec) { fs::remove(tmpPath, ec); return ""; }

		return newPath.string();
	}
}
