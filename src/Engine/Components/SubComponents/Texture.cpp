#include "Texture.h"
#include <IL/il.h>
#include <IL/ilu.h>
#include <IL/ilut.h>
#include <PrintLog/Log.h>
#include <filesystem>

namespace Engine
{
	const std::unordered_set<fs::path> Texture::textureExtensions = { ".png", ".jpg", ".jpeg", ".dds", ".tga", ".bmp" };

	void Texture::Release()
	{
		Destroy();
	}

	void Texture::UpdateFrom(const Texture& other)
	{
		if (!other.IsValid()) return;

		if (width != other.width || height != other.height)
		{
			Destroy();

			glGenTextures(1, &id);
			glBindTexture(GL_TEXTURE_2D, id);

			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, other.width, other.height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
			glBindTexture(GL_TEXTURE_2D, 0);
		}

		glCopyImageSubData(other.id, GL_TEXTURE_2D, 0, 0, 0, 0, id, GL_TEXTURE_2D, 0, 0, 0, 0, other.width, other.height, 1);

		m_settings = other.m_settings;
		glBindTexture(GL_TEXTURE_2D, id);
		ApplySampling(m_settings);
		glBindTexture(GL_TEXTURE_2D, 0);

		width = other.width;
		height = other.height;
		channels = other.channels;
		m_id = other.m_id;
		m_name = other.m_name;
		m_path = other.m_path;
	}

	bool Texture::DecodeImage(const std::string& filePath, const TextureMeta& settings, std::vector<unsigned char>& pixels, int& width, int& height)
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

	bool Texture::Load(const std::string& filePath, const TextureMeta& settings)
	{
		std::vector<unsigned char> pixels;
		int w = 0, h = 0;
		if (!DecodeImage(filePath, settings, pixels, w, h)) return false;
		if (!LoadRaw(w, h, 4, pixels.data(), settings)) return false;

		SetPath(filePath);
		return true;
	}

	bool Texture::LoadRaw(int width, int height, unsigned char channels, const unsigned char* data, const TextureMeta& settings)
	{
		if (!data || width <= 0 || height <= 0) return false;

		GLenum format;
		GLint internalFormat;
		switch (channels)
		{
		case 1: format = GL_RED;  internalFormat = GL_R8;    break;
		case 2: format = GL_RG;   internalFormat = GL_RG8;   break;
		case 3: format = GL_RGB;  internalFormat = GL_RGB8;  break;
		case 4: format = GL_RGBA; internalFormat = GL_RGBA8; break;
		default: return false;
		}

		Destroy();

		glGenTextures(1, &id);
		glBindTexture(GL_TEXTURE_2D, id);

		GLint prevAlign = 4;
		glGetIntegerv(GL_UNPACK_ALIGNMENT, &prevAlign);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, format, GL_UNSIGNED_BYTE, data);
		glPixelStorei(GL_UNPACK_ALIGNMENT, prevAlign);

		m_settings = settings;
		ApplySampling(settings);

		glBindTexture(GL_TEXTURE_2D, 0);

		this->width = width;
		this->height = height;
		this->channels = channels;

		return glGetError() == GL_NO_ERROR;
	}

	void Texture::ApplySampling(const TextureMeta& settings)
	{
		const GLint wrap = (settings.Wrap == TextureWrap::Clamp) ? GL_CLAMP_TO_EDGE : GL_REPEAT;
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);

		const bool isLinear = (settings.Filter == TextureFilter::Linear);
		GLint minFilter = isLinear ? GL_LINEAR : GL_NEAREST;
		if (settings.generateMipmaps)
			minFilter = isLinear ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST_MIPMAP_NEAREST;

		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minFilter);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, isLinear ? GL_LINEAR : GL_NEAREST);

		if (settings.generateMipmaps) glGenerateMipmap(GL_TEXTURE_2D);
	}

	void Texture::Destroy()
	{
		if (id != 0)
		{
			glDeleteTextures(1, &id);
			id = 0;
		}
		width = height = 0;
		SetPath("");
	}

	void Texture::Bind(unsigned int unit) const
	{
		glActiveTexture(GL_TEXTURE0 + unit);
		glBindTexture(GL_TEXTURE_2D, id);
	}

	void Texture::Unbind(unsigned int unit)
	{
		glActiveTexture(GL_TEXTURE0 + unit);
		glBindTexture(GL_TEXTURE_2D, 0);
	}
}