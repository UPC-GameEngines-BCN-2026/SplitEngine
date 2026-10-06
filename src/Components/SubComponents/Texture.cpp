#include "Texture.h"
#include <SDL3/SDL_surface.h>
#include <SDL3_image/SDL_image.h>
#include <PrintLog/Log.h>

bool Texture::Load(const std::string& filePath, const TextureSettings& settings)
{
	SDL_Surface* loaded = IMG_Load(filePath.c_str());
	if (!loaded)
	{
		LOG_ERROR("Could not load texture");
		return false;
	}

	// Set to RGBA32 format for OpenGL
	SDL_Surface* surface = SDL_ConvertSurface(loaded, SDL_PIXELFORMAT_RGBA32);
	SDL_DestroySurface(loaded);
	if (!surface)
	{
		LOG_ERROR("Could not convert texture to RGBA");
		return false;
	}

	if (settings.flipVertical) SDL_FlipSurface(surface, SDL_FLIP_VERTICAL);

	Destroy();

	width = surface->w;
	height = surface->h;

	glGenTextures(1, &id);
	glBindTexture(GL_TEXTURE_2D, id);

	const GLint wrap = (settings.wrap == TextureWrap::Clamp) ? GL_CLAMP_TO_EDGE : GL_REPEAT;
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);

	const bool isLinear = (settings.Filter == TextureFilter::Linear);
	GLint minFilter = isLinear ? GL_LINEAR : GL_NEAREST;

	if (settings.generateMipmaps) minFilter = isLinear ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST_MIPMAP_NEAREST;

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minFilter);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, isLinear ? GL_LINEAR : GL_NEAREST);

	// Set the row length to the pitch of the surface divided by 4 (since it's RGBA32, 4 bytes per pixel)
	glPixelStorei(GL_UNPACK_ROW_LENGTH, surface->pitch / 4);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, surface->pixels);
	glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);

	if (settings.generateMipmaps) glGenerateMipmap(GL_TEXTURE_2D);

	SDL_DestroySurface(surface);
	glBindTexture(GL_TEXTURE_2D, 0);

	path = filePath;
	return true;
}

void Texture::Destroy()
{
	if (id != 0)
	{
		glDeleteTextures(1, &id);
		id = 0;
	}
	width = height = 0;
	path.clear();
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