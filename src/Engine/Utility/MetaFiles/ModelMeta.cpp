#include "ModelMeta.h"
#include "Resources/ResourceManager.h"

void ModelMeta::DrawInspector() {
	if (m_guid == 0) return;

	ImGui::Text("Model Settings");

	ImGui::SeparatorText("Transform");

	ImGui::SliderFloat("Scale", &scale, 1.f, 1000.f);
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
		ResourceManager::Get().RegisterResource(*this);
	}
}