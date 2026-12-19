#include "ModelMeta.h"
#include "Resources/ResourceManager.h"

namespace Engine
{
	void ModelMeta::DrawInspector() {
		if (m_guid == 0) return;

		ImGui::Text("Model Settings: %s", fs::path(m_assetPath).stem().string().c_str());
		ImGui::Text("References: %d", ResourceManager::Get().GetRefernceCount(m_guid));

		ImGui::SeparatorText("Transform");

		ImGui::DragFloat("Scale", &scale, 0.01f, 0.01f, 1000.f, "%.2f");
		ImGui::Checkbox("Center Pivots", &centerPivots);
		ImGui::Checkbox("Flip UVs", &flipUVs);

		ImGui::SeparatorText("Geometry");
		ImGui::Checkbox("Calculate Tangents", &calcTangents);
		ImGui::Checkbox("Generate Normals", &generateNormals);
		ImGui::Checkbox("Smooth Normals", &smoothNormals);
		ImGui::Checkbox("Join Identical Vertices", &joinIdenticalVertices);
		ImGui::Checkbox("Merge Meshes", &mergeMeshes);

		ImGui::SeparatorText("Materials");
		ImGui::Checkbox("Import materials", &importMaterials);

		if (ImGui::Button("Apply Settings"))
		{
			std::error_code ec;
			Json::Save(FileSystem::GetMetaPath(m_assetPath, ec).string().c_str(), *this);
			AssetMeta meta = *this;
			ResourceManager::Get().RegisterResource(meta);
			*this = std::get<ModelMeta>(meta);
		}
	}
}