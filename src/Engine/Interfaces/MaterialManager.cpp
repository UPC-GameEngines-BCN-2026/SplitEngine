#include "MaterialManager.h"

using json = nlohmann::json;

MaterialManager::MaterialManager()
{
	defaultMaterial = nullptr;
}

void MaterialManager::Init()
{
	FindMaterials();
}

void MaterialManager::Destroy()
{
	materialCache.clear();
	if (defaultMaterial) defaultMaterial->Destroy();
}

void MaterialManager::CreateMaterial(const fs::path path)
{
	auto material = std::make_shared<Material>();
	SaveMaterial(*material, path);
	materialCache[material->GetId()] = material;
}

void MaterialManager::SaveMaterial(const Material& material, const fs::path path)
{
	std::filesystem::create_directories(path.parent_path());
	std::ofstream file(path);
	file << json(material).dump(3);
	materialPaths[material.GetId()] = path;
}

void MaterialManager::FindMaterials()
{

}

std::shared_ptr<Material> MaterialManager::LoadMaterials(uint64_t id)
{
	if (auto it = materialCache.find(id); it != materialCache.end())
		if (auto material = it->second.lock()) return material;

	auto path = materialPaths.find(id);
	if (path == materialPaths.end()) return defaultMaterial;

	auto material = std::make_shared<Material>();
	json::parse(std::ifstream(path->second)).get_to(material);
	materialCache[id] = material;

	return material;
}