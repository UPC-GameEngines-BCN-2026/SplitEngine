#include "Sprite.h"
#include "TextureManager.h"
#include <Engine/PrintLog/Log.h>

bool Sprite::Load(const std::string& path, const TextureSettings& settings)
{
    auto texture = TextureManager::Get(path, settings);
    if (!texture) 
    { 
        LOG_ERROR("Could not load texture with path: ", path);
        return false; 
    }

    this->texture = texture;
    this->settings = settings;
    this->path = path; 

    return true;
}

void Sprite::Destroy() { texture.reset(); }
void Sprite::SetPath(const std::string& path) { if (this->path != path) Load(path, settings); }