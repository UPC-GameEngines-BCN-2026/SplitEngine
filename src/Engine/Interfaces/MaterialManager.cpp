#include "MaterialManager.h"
#include <Components/Material.h>
#include <Utility/AssetRegistry.h>
#include <Geometry/ModelImporter.h>
#include <Scene/SceneManager.h>
#include <Components/MeshRenderer.h>

MaterialManager::MaterialManager()
{

}

void MaterialManager::Init()
{
	defaultMaterial = std::make_shared<Material>();
	defaultMaterial->name = "DefaultMaterial";
	defaultMaterial->Init();

	// Registers this asset as a .mat so it can be seen in inspector
	AssetRegistry::Get().Register(".mat", [this](const fs::path& path)->std::shared_ptr<IAsset>
		{
			return LoadMaterialFromPath(path);
		});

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

std::shared_ptr<Material> MaterialManager::CreateMaterial(const fs::path path)
{
	auto material = std::make_shared<Material>(path.stem().string());
	material->SetAssetPath(path);
	SaveMaterial(*material, path);
	materialCache[material->GetId()] = material;
	ModelImporter::SerializeMaterial(material);
	return material;
}

fs::path MaterialManager::SaveMaterial(const Material& material, const fs::path path)
{
	if (path.empty()) return "";

	std::error_code ec;
	if (path.has_parent_path())
	{
		fs::create_directories(path.parent_path());
		if (ec) { LOG_ERROR("Cannot create dir", path.parent_path().string(), ":", ec.message()); return""; }
	}
	std::ofstream file(path);

	if (!file.is_open()) { LOG_ERROR("Cannot write material", path.string()); return ""; }
	file << json(material).dump(3);

	materialPaths[material.GetId()] = path;
	std::string newPath = ModelImporter::SerializeMaterial(std::make_shared<Material>(material));

	for (auto& obj : SceneManager::GetActiveScene()->GetGameObjects()) {
		MeshRenderer* renderer = obj.second->TryGetComponent<MeshRenderer>();
		if (!renderer) continue;
		for (auto& mat : renderer->materials) {
			if (mat->name == material.name) {
				mat->Destroy();
				mat = nullptr;
				mat = std::make_shared<Material>(material);
			}
		}
	}
	return newPath;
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

		materialPaths[id] = assetsFolder.path();
	}
}

std::shared_ptr<Material> MaterialManager::LoadMaterial(uint64_t id)
{
	if (auto it = materialCache.find(id); it != materialCache.end())
		if (auto material = it->second.lock()) return material;

	auto path = materialPaths.find(id);
	if (path == materialPaths.end() || path->second.extension() != ".mat") return defaultMaterial;

	std::ifstream file(path->second);
	json j = json::parse(file, nullptr, false);
	if (j.is_discarded()) return defaultMaterial;

	// Make start from Assets folder and not from C:\ etc.
	auto material = std::make_shared<Material>(path->second.stem().string());
	material->SetAssetPath(path->second);
	j.get_to(*material);
	materialCache[id] = material;

	return material;
}

std::shared_ptr<Material> MaterialManager::LoadMaterialFromPath(const fs::path& path)
{
	std::ifstream file(path);
	if (!file.is_open()) return nullptr;

	json j = json::parse(file, nullptr, false);

	if (j.is_discarded())  return nullptr;
	if (!j.contains("id")) return nullptr;

	uint64_t id = j["id"];
	if (!materialPaths.count(id)) materialPaths[id] = path;

	return LoadMaterial(id);
}