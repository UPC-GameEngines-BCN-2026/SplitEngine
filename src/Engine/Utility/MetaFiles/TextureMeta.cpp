#include "TextureMeta.h"
#include "Resources/ResourceManager.h"

namespace Engine
{
	void TextureMeta::DrawInspector() {
		if (m_guid == 0) return;

		ImGui::Text("Texture Settings: %s", fs::path(m_assetPath).stem().string().c_str());
		ImGui::Text("References: %d", ResourceManager::Get().GetRefernceCount(m_guid));
		ImGui::Spacing();

		if (ImGui::BeginCombo("Texture Filter", Filter == TextureFilter::Linear ? "Linear" : "Nearest")) {
			if (ImGui::Selectable("Linear", Filter == TextureFilter::Linear)) Filter = TextureFilter::Linear;
			if (ImGui::Selectable("Nearest", Filter == TextureFilter::Nearest)) Filter = TextureFilter::Nearest;
			ImGui::EndCombo();
		}

		if (ImGui::BeginCombo("Texture Wrap", Wrap == TextureWrap::Clamp ? "Clamp" : "Repeat")) {
			if (ImGui::Selectable("Clamp", Wrap == TextureWrap::Clamp)) Wrap = TextureWrap::Clamp;
			if (ImGui::Selectable("Repeat", Wrap == TextureWrap::Repeat)) Wrap = TextureWrap::Repeat;
			ImGui::EndCombo();
		}

		ImGui::Checkbox("Generate Mipmaps", &generateMipmaps);
		ImGui::Checkbox("Flip Vertical", &flipVertical);
		ImGui::Checkbox("Flip Horizontal", &flipHorizontal);

		if (ImGui::Button("Apply Settings"))
		{
			std::error_code ec;
			Json::Save(FileSystem::GetMetaPath(m_assetPath, ec).string().c_str(), *this);
			AssetMeta meta = *this;
			ResourceManager::Get().RegisterResource(meta);
		}
	}
}