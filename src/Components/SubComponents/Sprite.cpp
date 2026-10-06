#include "Sprite.h"
#include <PrintLog/Log.h>

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>

bool Sprite::Load(const std::string& path, const TextureSettings& settings)
{
	// For a future: FileManager::GetTexture(path, settings);
	if (!texture) texture = std::make_shared<Texture>();
	if (!texture->Load(path, settings))
	{
		LOG_ERROR("Could not load texture with path: ", path);
		texture.reset();
		return false;
	}
	return true;
}

void Sprite::Destroy()
{
	if (texture)
	{
		texture->Destroy();
		texture.reset();
	}
}