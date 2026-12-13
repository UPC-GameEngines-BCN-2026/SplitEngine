#include "Texture.h"
#include <IL/il.h>
#include <IL/ilu.h>
#include <IL/ilut.h>
#include <PrintLog/Log.h>
#include <filesystem>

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

    width = other.width;
    height = other.height;
    channels = other.channels;
	m_id = other.m_id;
	m_name = other.m_name;
	m_path = other.m_path;
}

bool Texture::Load(const std::string& filePath, const TextureMeta& settings)
{
	ILuint ImgId = 0;
	ilGenImages(1, &ImgId);
	ilBindImage(ImgId);

	ILboolean image = ilLoadImage(filePath.c_str());
	if (!image)
	{
		LOG_ERROR("Could not load texture: ", filePath);
		ilDeleteImages(1, &ImgId);
		return false;
	}

	// Set to RGBA format for OpenGL
	if (!ilConvertImage(IL_RGBA, IL_UNSIGNED_BYTE))
	{
		LOG_ERROR("Could not convert texture to RGBA");
		ilDeleteImages(1, &ImgId);
		return false;
	}

	std::filesystem::path path = filePath;
	if (settings.flipVertical || path.extension() == ".tga") iluFlipImage();
	if (settings.flipHorizontal) iluMirror();

	Destroy();

	width = ilGetInteger(IL_IMAGE_WIDTH);
	height = ilGetInteger(IL_IMAGE_HEIGHT);

	glGenTextures(1, &id);
	glBindTexture(GL_TEXTURE_2D, id);

	const GLint wrap = (settings.Wrap == TextureWrap::Clamp) ? GL_CLAMP_TO_EDGE : GL_REPEAT;
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);

	const bool isLinear = (settings.Filter == TextureFilter::Linear);
	GLint minFilter = isLinear ? GL_LINEAR : GL_NEAREST;

	if (settings.generateMipmaps) minFilter = isLinear ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST_MIPMAP_NEAREST;

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minFilter);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, isLinear ? GL_LINEAR : GL_NEAREST);

	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, ilGetData());

	if (settings.generateMipmaps) glGenerateMipmap(GL_TEXTURE_2D);

	ilDeleteImages(1, &ImgId);
	glBindTexture(GL_TEXTURE_2D, 0);

	SetPath(filePath);
	return true;
}

bool Texture::LoadRaw(int width, int height, unsigned char channels, const unsigned char* data) {
    if (!data || width <= 0 || height <= 0) return false;

    GLenum format;

    switch (channels)
    {
        case 1: format = GL_RED; break;
        case 2: format = GL_RG; break;
        case 3: format = GL_RGB; break;
        case 4: format = GL_RGBA; break;
        default: return false;
    }

    Destroy();

    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glBindTexture(GL_TEXTURE_2D, 0);

    this->width = width;
    this->height = height;
    this->channels = channels;

    return glGetError() == GL_NO_ERROR;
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