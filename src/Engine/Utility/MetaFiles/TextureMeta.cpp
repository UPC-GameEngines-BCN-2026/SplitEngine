#include "TextureMeta.h"
#include "Resources/ResourceManager.h"
#include "Components/SubComponents/Texture.h"

namespace Engine
{
	void TextureMeta::DrawInspector() {
		if (m_guid == 0) return;

		if (textureId == 0) LoadTexturePreview();

		ImGui::Text("Texture Settings: %s", fs::path(m_assetPath).stem().string().c_str());
		ImGui::Text("References: %d", ResourceManager::Get().GetRefernceCount(m_guid));
		ImGui::Spacing();

		if (ImGui::BeginCombo("Texture Filter", Filter == TextureFilter::Linear ? "Linear" : "Nearest")) {
			if (ImGui::Selectable("Linear", Filter == TextureFilter::Linear)) {
				Filter = TextureFilter::Linear;
				LoadTexturePreview();
			}
			if (ImGui::Selectable("Nearest", Filter == TextureFilter::Nearest)) {
				Filter = TextureFilter::Nearest;
				LoadTexturePreview();
			}
			ImGui::EndCombo();
		}

		if (ImGui::BeginCombo("Texture Wrap", Wrap == TextureWrap::Clamp ? "Clamp" : "Repeat")) {
			if (ImGui::Selectable("Clamp", Wrap == TextureWrap::Clamp)) {
				Wrap = TextureWrap::Clamp;
				LoadTexturePreview();
			}
			if (ImGui::Selectable("Repeat", Wrap == TextureWrap::Repeat)) {
				Wrap = TextureWrap::Repeat;
				LoadTexturePreview();
			}
			ImGui::EndCombo();
		}

		if (ImGui::Checkbox("Generate Mipmaps", &generateMipmaps)) LoadTexturePreview();
		if (ImGui::Checkbox("Flip Vertical", &flipVertical)) LoadTexturePreview();
		if (ImGui::Checkbox("Flip Horizontal", &flipHorizontal)) LoadTexturePreview();

		ImGui::Image(textureId, { textureW, textureH });

		if (ImGui::Button("Apply Settings"))
		{
			std::error_code ec;
			Json::Save(FileSystem::GetMetaPath(m_assetPath, ec).string().c_str(), *this);
			AssetMeta meta = *this;
			ResourceManager::Get().RegisterResource(meta);
			LoadTexturePreview();
		}
	}

	void TextureMeta::LoadTexturePreview() {
		std::shared_ptr<Texture> texture = std::make_shared<Texture>(fs::path(m_assetPath).stem().string(), m_assetPath);
		texture->Load(m_assetPath, *this);
		textureId = texture->id;
		textureW = textureSlotWidth;
		textureH = texture->height * (textureSlotWidth / texture->width);
	}
}