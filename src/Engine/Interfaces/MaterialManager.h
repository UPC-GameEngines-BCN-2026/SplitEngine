#pragma once

#include "ResourceManager.h"
#include <cstdint>
#include <unordered_map>
#include <Engine/Geometry/Material.h>

// The materials will be stores as .mat
class MaterialManager : public ResourceManager
{
public:
	static MaterialManager& Get()
	{
		static MaterialManager instance;
		return instance;
	}
	MaterialManager();

	void Init() override;
	void Destroy() override;

	void CreateMaterial(const fs::path path);
	void SaveMaterial(const Material& material, const fs::path path);

	// To find the materials in the project folder (Assets)
	void FindMaterials();
	std::shared_ptr<Material> LoadMaterials(uint64_t id);

private:
	std::unordered_map<uint64_t, std::filesystem::path> materialPaths;
	std::unordered_map<uint64_t, std::weak_ptr<Material>> materialCache;
	std::shared_ptr<Material> defaultMaterial;
};