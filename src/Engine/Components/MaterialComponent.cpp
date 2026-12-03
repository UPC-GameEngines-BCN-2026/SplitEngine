#include "MaterialComponent.h"
#include "MeshRenderer.h"
#include "GameObject/GameObject.h"
#include <Component/ComponentRegistry.h>

REGISTER_COMPONENT_WITH_NAME(MaterialComponent, Material);

void MaterialComponent::DrawInspectorFields()
{
	ImGui::PushID(this);

	AssetSelector::AssetAction onSelect = [this](fs::path p) {
		if (auto m = MaterialManager::Get().LoadMaterialFromPath(p)) SetAsset(m);
		};
	AssetSelector::AssetAction onDeselect = [](fs::path) {};

	fs::path current = asset ? asset->GetPath() : fs::path();
	materialSelector.Show("Material", { ".mat" }, onSelect, onDeselect, current, false);

	if (asset) { ImGui::Separator(); asset->DrawInspectorFields(); }
	else ImGui::TextDisabled("No Material");

	for (auto& t : asset->textures)
	{
		ImGui::Separator();
		int r = asset->baseColor.r;
		int g = asset->baseColor.g;
		int b = asset->baseColor.b;
		int a = asset->baseColor.a;

		if (ImGui::DragInt("R", &r, 1, 0, 255)) asset->baseColor.r = r / 255.0f;
		if (ImGui::DragInt("G", &g, 1, 0, 255)) asset->baseColor.g = g / 255.0f;
		if (ImGui::DragInt("B", &b, 1, 0, 255)) asset->baseColor.b = b / 255.0f;
		if (ImGui::DragInt("A", &a, 1, 0, 255)) asset->baseColor.a = a / 255.0f;
	}

	ImGui::PopID();
}

void MaterialComponent::SetAsset(std::shared_ptr<Material> m)
{
	asset = m;
	if (auto go = GetGameObject())
		if (auto* r = go->TryGetComponent<MeshRenderer>()) r->ReplaceMaterial(slot, m);
}

void MaterialComponent::Destroy()
{ 
	if (auto go = gameObject.lock())
		if (auto* mesh = go->TryGetComponent<Mesh>()) 
			mesh->DeleteMaterial();
	asset.reset();
}