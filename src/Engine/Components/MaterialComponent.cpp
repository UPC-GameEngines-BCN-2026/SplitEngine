#include "MaterialComponent.h"
#include "MeshRenderer.h"
#include "GameObject/GameObject.h"
#include <Component/ComponentRegistry.h>

namespace Engine
{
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
		{
			if (auto* r = go->TryGetComponent<MeshRenderer>())
			{
				bool replaced = false;
				for (auto& [id, mc] : go->GetComponents<MaterialComponent>())
					if (mc.get() != this && mc->slot == slot) replaced = true;

				if (!replaced && slot >= 0 && slot < (int)r->materials.size()) r->materials[slot].reset();
			}
		}
		asset.reset();
	}
}