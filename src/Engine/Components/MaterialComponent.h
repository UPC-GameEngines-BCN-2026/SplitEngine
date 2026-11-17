#pragma once
#include <Component/Component.h>
#include <Components/Material.h>
#include <Interfaces/MaterialManager.h>
#include <Utility/Json.h>
/*Engine should not include Editor classes*/ #include "../Editor/Widgets/AssetSelector.h"

class MaterialComponent : public Component
{
public:
	MaterialComponent() { typeId = GetTypeId<MaterialComponent>(); }
	explicit MaterialComponent(std::shared_ptr<Material> m, int s = 0) : MaterialComponent()
	{
		asset = std::move(m);
		slot = s;
	}

	void DrawInspectorFields() override;
	bool CanBeRemoved() const override { return false; }
	void SetAsset(std::shared_ptr<Material> m);
	void Destroy() override { asset.reset(); }

	std::shared_ptr<Material> asset;
	int slot = 0;
	AssetSelector materialSelector;
};

inline void to_json(json& j, const MaterialComponent& c)
{
	j["asset"] = c.asset ? c.asset->GetId() : 0;
	j["slot"] = c.slot;
}

inline void from_json(const json& j, MaterialComponent& c)
{
	c.slot = j.value("slot", 0);
	c.asset = MaterialManager::Get().LoadMaterial(j.value("asset", 0ull));
}