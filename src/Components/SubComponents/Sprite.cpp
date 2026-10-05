#include "Sprite.h"
#include <PrintLog/Log.h>

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>

bool Sprite::Load(const std::string& filePath)
{
	SDL_Surface* loaded = IMG_Load(filePath.c_str());
	if (!loaded)
	{
		LOG_ERROR("Sprite: could not load texture");
		return false;
	}

	// Set to RGBA32 format for OpenGL
	SDL_Surface* surface = SDL_ConvertSurface(loaded, SDL_PIXELFORMAT_RGBA32);
	SDL_DestroySurface(loaded);
	if (!surface)
	{
		LOG_ERROR("Sprite: could not convert texture to RGBA");
		return false;
	}

	SDL_FlipSurface(surface, SDL_FLIP_VERTICAL);

	width = surface->w;
	height = surface->h;

	Destroy();

	glGenTextures(1, &texture);
	glBindTexture(GL_TEXTURE_2D, texture);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	// Set the row length to the pitch of the surface divided by 4 (since it's RGBA32, 4 bytes per pixel)
	glPixelStorei(GL_UNPACK_ROW_LENGTH, surface->pitch / 4);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, surface->pixels);
	glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);

	SDL_DestroySurface(surface);
	glBindTexture(GL_TEXTURE_2D, 0);

	path = filePath;
	return true;
}

void Sprite::Destroy()
{
	if (texture)
	{
		glDeleteTextures(1, &texture);
		texture = 0;
	}
}