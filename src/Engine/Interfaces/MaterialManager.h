#pragma once

#include "ResourceManager.h"
#include <cstdint>
#include <unordered_map>

#include <Engine/Utility/FileSystem.h>

class Material;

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

	std::shared_ptr<Material> CreateMaterial(const fs::path path);
	void SaveMaterial(const Material& material, const fs::path path);

	// To find the materials in the project folder (Assets)
	void FindMaterials();
	std::shared_ptr<Material> LoadMaterial(uint64_t id);
	std::shared_ptr<Material> LoadMaterialFromPath(const fs::path& path);

private:
	std::unordered_map<uint64_t, std::filesystem::path> materialPaths;
	std::unordered_map<uint64_t, std::weak_ptr<Material>> materialCache;
	std::shared_ptr<Material> defaultMaterial;
};