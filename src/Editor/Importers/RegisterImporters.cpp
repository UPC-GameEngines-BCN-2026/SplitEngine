#include "RegisterImporters.h"
#include <variant>
#include <IL/il.h>
#include <IL/ilu.h>
#include <Resources/ResourceManager.h>
#include "ModelImporter.h"
#include "TextureImporter.h"
#include "AudioImporter.h"

namespace Editor
{
	using namespace Engine;

	void RegisterImporters()
	{
		ilInit();
		iluInit();
		Texture::SetDecoder(&TextureImporter::DecodeImage);
		AudioClip::SetLoader(&AudioImporter::LoadFromFile);

		ResourceManager::RegisterImporter(MODEL, [](AssetMeta& meta) -> std::string {
			auto* m = std::get_if<ModelMeta>(&meta);
			return m ? ModelImporter::SerializeModel(m->m_assetPath, m->m_guid, *m) : "";
			});
		ResourceManager::RegisterImporter(TEXTURE, [](AssetMeta& meta) -> std::string {
			auto* m = std::get_if<TextureMeta>(&meta);
			return m ? TextureImporter::SerializeTexture(m->m_assetPath, m->m_guid, *m) : "";
			});
		ResourceManager::RegisterImporter(AUDIO, [](AssetMeta& meta) -> std::string {
			auto* m = std::get_if<AudioMeta>(&meta);
			return m ? AudioImporter::Serialize(m->m_assetPath, m->m_guid, *m) : "";
			});
	}
}