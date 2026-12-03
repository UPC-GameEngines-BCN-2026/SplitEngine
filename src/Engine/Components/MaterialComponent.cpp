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

	ImGui::Separator();
	if (ImGui::BeginMenu("Base Color"))
	{
		auto& c = asset->baseColor;

		float color[4] = { c.r, c.g, c.b, c.a };
		ImGuiColorEditFlags flags = ImGuiColorEditFlags_PickerHueWheel | ImGuiColorEditFlags_NoSidePreview | ImGuiColorEditFlags_AlphaBar;
		ImGui::ColorPicker4("Color wheel", color, flags); // Change to a reference

		ImGui::EndMenu();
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