#include "MaterialManager.h"
#include <Components/Material.h>
#include <Utility/AssetRegistry.h>
#include <Geometry/ModelImporter.h>
#include <Scene/SceneManager.h>
#include <Components/MeshRenderer.h>

namespace Engine
{
	MaterialManager::MaterialManager() {}

	void MaterialManager::Init()
	{
		defaultMaterial = std::make_shared<Material>();
		defaultMaterial->name = "DefaultMaterial";

		// Registers this asset as a .mat so it can be seen in inspector
		AssetRegistry::Get().RegisterAsset(".mat", [this](const fs::path& path)->std::shared_ptr<IAsset>
			{
				return LoadMaterialFromPath(path);
			});

		FindMaterials();
	}

	void MaterialManager::Update(float dt) { PollChanges(dt); }

	void MaterialManager::Destroy()
	{
		materialCache.clear();
		materialPaths.clear();
		if (defaultMaterial) defaultMaterial.reset();
	}

	std::shared_ptr<Material> MaterialManager::CreateMaterial(const fs::path path)
	{
		auto material = std::make_shared<Material>(path.stem().string());
		material->SetAssetPath(path);
		SaveMaterial(*material, path, true);
		materialCache[material->GetId()] = material;
		//ModelImporter::SerializeMaterial(material, path.string());
		return material;
	}

	void MaterialManager::CreateModelMaterials(std::vector<std::shared_ptr<Material>>& materials, const fs::path& folder)
	{
		std::error_code ec;
		for (auto& src : materials)
		{
			if (!src) continue;
			const fs::path file = folder / (FileSystem::SanitizeFileName(src->name) + ".mat");
			if (fs::exists(file, ec))
			{
				src->SetAssetPath(file);
				continue;
			}

			auto mat = CreateMaterial(file);
			if (!mat) continue;
			mat->name = src->name;
			mat->baseColor = src->baseColor;
			mat->metallic = src->metallic;
			mat->roughness = src->roughness;
			for (int i = 0; i < TextureTypeLength; ++i)
				if (!src->textures[i].path.empty())
					mat->textures[i].SetPath(src->textures[i].path);
			mat->Save();
			src = mat;
		}
	}

	fs::path MaterialManager::SaveMaterial(Material& material, const fs::path path, bool updateLibrary)
	{
		material.dirty = false;
		if (path.empty()) return "";

		std::error_code ec;
		if (path.has_parent_path())
		{
			fs::create_directories(path.parent_path(), ec);
			if (ec) { LOG_ERROR("Cannot create dir", path.parent_path().string(), ":", ec.message()); return ""; }
		}

		std::ofstream file(path);
		if (!file.is_open()) { LOG_ERROR("Cannot write material", path.string()); return ""; }
		file << json(material).dump(3);
		file.close();

		std::error_code tec;
		material.lastWrite = fs::last_write_time(path, tec);

		materialPaths[material.GetId()] = path;

		if (auto it = materialCache.find(material.GetId()); it != materialCache.end())
			if (auto live = it->second.lock(); live && live.get() != &material)
				if (!live->Reload()) LOG_WARNING("Could not load live material with id: ", material.GetId());

		/*if (updateLibrary) {
			fs::path libPath = UpdateLibrary(material);
			materialPaths[material.GetId()] = libPath;
			return libPath;
		}*/
		return path;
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

		std::error_code ec;
		auto material = std::make_shared<Material>(path->second.stem().string());
		/*
		fs::path metaPath;
		if (FileSystem::HasValidMetaFile(path->second, ec)) metaPath = FileSystem::GetMetaPath(path->second, ec);
		else metaPath = FileSystem::AddMetaFile(path->second, ec);

		fs::path libPath = Json::Load<Meta>(metaPath.string().c_str()).libPath;
		auto material = ModelImporter::DeserializeMaterial(libPath.string());
		*/
		material->SetAssetPath(path->second);
		j.get_to(*material);
		material->lastWrite = fs::last_write_time(path->second, ec);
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

	void MaterialManager::PollChanges(float dt)
	{
		pollTimer += dt;
		const bool poll = pollTimer >= 0.5f;
		if (poll) pollTimer = 0.f;

		for (auto it = materialCache.begin(); it != materialCache.end(); )
		{
			auto mat = it->second.lock();
			if (!mat) { it = materialCache.erase(it); continue; }
			++it;

			if (mat->dirty)
			{
				mat->dirtyTimer += dt;
				if (mat->dirtyTimer > 0.3f)
					SaveMaterial(*mat, mat->assetPath, false);
			}
			else if (poll)
			{
				std::error_code ec;
				auto t = fs::last_write_time(mat->assetPath, ec);
				if (!ec && t != mat->lastWrite) mat->Reload();
			}
		}
	}

	void MaterialManager::BindModelMaterials(const std::shared_ptr<Model>& model, const fs::path& folder)
	{
		CreateModelMaterials(model->materials, folder);

		for (auto& src : model->materials)
		{
			if (!src) continue;
			fs::path file = folder / (FileSystem::SanitizeFileName(src->name) + ".mat");
			if (auto mat = LoadMaterialFromPath(file)) src = mat;
		}
	}

	fs::path MaterialManager::ModelMaterialsFolder(const fs::path& modelPath)
	{
		std::error_code ec;
		return FileSystem::AssetsPath(ec) / "Materials" / modelPath.stem();
	}

	void MaterialManager::OnAssetMoved(const fs::path& from, const fs::path& to)
	{
		std::error_code ec;
		const fs::path f = fs::absolute(from, ec).lexically_normal();
		const fs::path t = fs::absolute(to, ec).lexically_normal();

		for (auto& [id, p] : materialPaths)
		{
			const fs::path rel = fs::absolute(p, ec).lexically_normal().lexically_relative(f);
			if (rel.empty() || *rel.begin() == fs::path("..")) continue;

			p = (rel == fs::path(".")) ? t : t / rel;
			if (auto it = materialCache.find(id); it != materialCache.end())
				if (auto m = it->second.lock()) m->SetAssetPath(p);
		}
	}

	void MaterialManager::OnAssetCopied(const fs::path& to)
	{
		auto newId = [this](const fs::path& file) {
			if (file.extension() != ".mat") return;

			std::ifstream in(file);
			json j = json::parse(in, nullptr, false);
			in.close();
			if (j.is_discarded() || !j.contains("id")) return;

			const uint64_t id = ID::GetID();
			j["id"] = id;

			std::ofstream out(file);
			out << j.dump(3);
			materialPaths[id] = file;
			};

		std::error_code ec;
		if (fs::is_directory(to, ec))
		{
			for (const auto& e : fs::recursive_directory_iterator(to, ec))
				if (e.is_regular_file()) newId(e.path());
		}
		else newId(to);
	}

	fs::path MaterialManager::UpdateLibrary(const Material& material)
	{
		return ModelImporter::SerializeMaterial(std::make_shared<Material>(material), material.assetPath.string());
	}
}