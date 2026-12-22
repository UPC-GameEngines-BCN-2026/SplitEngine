#include "Sprite.h"
#include "TextureManager.h"
#include <PrintLog/Log.h>
#include "Resources/ResourceManager.h"

namespace Engine
{
    bool Sprite::Load(const std::string& path, const TextureMeta& settings)
    {

        auto texture = ResourceManager::Get().RequestResource<Texture>(Json::Load<Meta>(FileSystem::GetMetaPath(path, std::error_code()).string().c_str()).m_guid);
        if (!texture)
        {
            LOG_ERROR("Could not load texture with path: ", path);
            return false;
        }

        texture->SetPath(path);
        this->texture = texture;
        this->settings = settings;
        this->path = path;

        return true;
    }

    void Sprite::Destroy() { texture.reset(); }
    void Sprite::SetPath(const std::string& path) { if (this->path != path) Load(path, settings); }
}