#include "MaterialManager.h"

using json = nlohmann::json;

MaterialManager::MaterialManager()
{

}

void MaterialManager::Init()
{
	defaultMaterial = std::make_shared<Material>();
	defaultMaterial->name = "DefaultMaterial";
	defaultMaterial->Init();
	FindMaterials();
}

void MaterialManager::Destroy()
{
	materialCache.clear();
	materialPaths.clear();
	if (defaultMaterial)
	{
		defaultMaterial->Destroy();
		defaultMaterial.reset();
	}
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
	materialPaths.clear();

	if (!fs::exists("Assets")) 
	{ 
		LOG_ERROR("No assets folder founded"); 
		return; 
	}

	for (auto& assetsFolder : fs::recursive_directory_iterator("Assets"))
	{
		if (!assetsFolder.is_regular_file() || assetsFolder.path().extension() != ".mat") continue;

		std::ifstream file(assetsFolder.path());
		json j = json::parse(file, nullptr, false);
		if (j.is_discarded() || !j.contains("id")) continue;
		
		uint64_t id = j["id"];
		if (materialPaths.count(id))
		{
			LOG_WARNING("Already exists a material with id: ", j["id"]);
			continue;
		}

		materialPaths[j["id"]] = assetsFolder.path();
	}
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