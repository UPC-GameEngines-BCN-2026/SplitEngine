#pragma once
#include <Component/Component.h>
#include <Components/Material.h>
#include <Modules/MaterialManager.h>
#include <Utility/Json.h>
/*Engine should not include Editor classes*/ #include "../Editor/Widgets/AssetSelector.h"
#include <PrintLog/Log.h>

namespace Engine
{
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
		bool CanBeRemoved() const override { return true; }
		void SetAsset(std::shared_ptr<Material> m);
		void Destroy() override;

		std::shared_ptr<Material> asset;
		int slot = 0;
		AssetSelector materialSelector;
	};

	inline void to_json(json& j, const MaterialComponent& c)
	{
		std::error_code ec;
		j["asset"] = (c.asset && !c.asset->GetPath().empty()) ? c.asset->GetId() : 0;
		j["path"] = (c.asset && !c.asset->GetPath().empty()) ? FileSystem::Relative(c.asset->GetPath(), ec, FileSystem::AssetsPath(ec)).generic_string() : "";
		j["slot"] = c.slot;
	}

	inline void from_json(const json& j, MaterialComponent& c)
	{
		c.slot = j.value("slot", 0);

		const uint64_t id = j.value("asset", 0ull);
		std::shared_ptr<Material> m = id ? MaterialManager::Get().LoadMaterial(id) : nullptr;

		const std::string relative = j.value("path", "");
		if ((!m || m->GetPath().empty()) && !relative.empty())
		{
			std::error_code ec;
			if (auto byPath = MaterialManager::Get().LoadMaterialFromPath(FileSystem::AssetsPath(ec) / relative))
				m = byPath;
		}
		c.asset = m;
		if (!c.asset) c.asset = MaterialManager::Get().GetDefaultMaterial();
	}
}