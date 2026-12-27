#include "ResourceManager.h"
#include <Geometry/ModelImporter.h>
#include <type_traits>
#include "Modules/EngineClass.h"
#include <Utility/AssetRegistry.h>
#include <Audio/AudioImporter.h>
#include <PrintLog/Log.h>
#include <Geometry/IndividualMesh.h>

namespace Engine
{
	bool ResourceManager::Init() {
		RegisterResourcesOnRegistry();
		LoadResourcesDB(RESOURCE_DB_PATH);
		return true;
	}

	void ResourceManager::Start() {

	}

	void ResourceManager::PreUpdate(float dt) {

	}

	void ResourceManager::Update(float dt) {

	}

	void ResourceManager::PostUpdate(float dt) {

	}

	void ResourceManager::Destroy() {
		SaveResourcesDB(RESOURCE_DB_PATH);
		for (auto& res : m_loadedResources) res.second->Release();
		m_loadedResources.clear();
		m_resourceDB.clear();
	}

	void ResourceManager::LoadResourcesDB(fs::path dbPath) {
		std::error_code ec;
		fs::path path = FileSystem::BasePath(ec) / dbPath;
		fs::create_directories(path.parent_path(), ec);
		ResourceDB db;
		if (!FileSystem::Exists(path, ec))
		{
			db.version = EngineClass::Get().GetEngineVersion();
			Json::Save(path.string().c_str(), db);
		}
		db = Json::Load<ResourceDB>(path.string().c_str());
		for (ResourceMetadata rMeta : db.resources) m_resourceDB.emplace(rMeta.id, rMeta);
	}

	void ResourceManager::SaveResourcesDB(fs::path dbPath) {
		ResourceDB db;
		db.version = EngineClass::Get().GetEngineVersion();
		std::error_code ec;
		fs::path path = FileSystem::BasePath(ec) / dbPath;
		for (auto& rMeta : m_resourceDB) db.resources.push_back(rMeta.second);
		Json::Save(path.string().c_str(), db);
	}

	bool ResourceManager::RegisterResource(AssetMeta& importSettings, bool override) {
		fs::path libPath = "";
		UID id = std::visit([](const auto& meta) { return meta.m_guid; }, importSettings);

		const std::string source = std::visit([](const auto& meta) { return std::string(meta.m_assetPath); }, importSettings);
		std::error_code stampEc;
		const auto written = fs::last_write_time(source, stampEc);
		const int64_t sourceTime = stampEc ? 0 : written.time_since_epoch().count();
		const auto bytes = fs::file_size(source, stampEc);
		const uint64_t sourceSize = stampEc ? 0 : bytes;

		if (!override) {
			std::lock_guard<std::recursive_mutex> lock(m_mutex);
			std::error_code ec;
			auto it = m_resourceDB.find(id);
			if (it != m_resourceDB.end() && it->second.sourceTime == sourceTime && it->second.sourceSize == sourceSize 
				&& FileSystem::Exists(it->second.libraryPath, ec))
				return true;
		}

		std::visit([&](auto& meta) {
			using T = std::decay_t<decltype(meta)>;

			switch (meta.m_type)
			{
			case TEXTURE:
				if constexpr (std::is_same_v<T, TextureMeta>)
					libPath = ModelImporter::SerializeTexture(meta.m_assetPath, meta.m_guid, meta);
				break;

			case MESH:
				break;

			case MODEL:
				if constexpr (std::is_same_v<T, ModelMeta>)
					libPath = ModelImporter::SerializeModel(meta.m_assetPath, meta.m_guid, meta);
				break;

			case SHADER:
				if constexpr (std::is_same_v<T, ShaderMeta>)
					libPath = ((ShaderMeta)meta).SaveLib();
				break;

			case SCENE:
				break;

			case AUDIO:
				if constexpr (std::is_same_v<T, AudioMeta>)
					libPath = AudioImporter::Serialize(meta.m_assetPath, meta.m_guid, meta);
				break;

			default:
				break;
			}
			}, importSettings);

		if (libPath.empty()) {
			std::string assetPath;
			int type = 0;
			std::visit([&](const auto& meta) { assetPath = meta.m_assetPath; type = (int)meta.m_type; }, importSettings);
			//LOG_ERROR("Import failed: ", assetPath, " (type ", type, ", id ", id, ")");
			return false;
		}

		if (auto* model = std::get_if<ModelMeta>(&importSettings))
		{
			std::error_code ec;
			fs::path metaPath = FileSystem::GetMetaPath(model->m_assetPath.c_str(), ec);
			if (FileSystem::Exists(metaPath, ec))
				Json::Save(metaPath.string().c_str(), *model);
		}

		ResourceMetadata rMeta;
		rMeta.id = id;
		std::visit([&](const auto& meta) {
			rMeta.resourceType = meta.m_type;
		}, importSettings);

		rMeta.libraryPath = FileSystem::ToProjectPath(libPath);
		rMeta.sourceTime = sourceTime;
		rMeta.sourceSize = sourceSize;

		std::lock_guard<std::recursive_mutex> lock(m_mutex);
		m_resourceDB[rMeta.id] = rMeta;
		m_dbDirty = true;

		if (auto* model = std::get_if<ModelMeta>(&importSettings)) {
			std::error_code ec;
			for (UID meshId : model->meshesId) {
				if (meshId == 0) continue;
				ResourceMetadata meshMeta;
				meshMeta.id = meshId;
				meshMeta.resourceType = MESH;
				fs::path name = std::to_string(meshId) + ".mesh";
				fs::path mPath = libPath.parent_path() / name;
				if (!FileSystem::Exists(mPath, ec)) continue;
				meshMeta.libraryPath = FileSystem::ToProjectPath(mPath);

				m_resourceDB[meshMeta.id] = meshMeta;
			}
		}

		// if already loaded, update the pointer
		auto it = m_loadedResources.find(rMeta.id);
		if (it != m_loadedResources.end())
		{
			auto fresh = InstantiateResource(rMeta.libraryPath, rMeta.id, rMeta.resourceType);
			if (!fresh) return true;

			if (rMeta.resourceType == MODEL)
			{
				auto freshModel = std::static_pointer_cast<Model>(fresh);
				auto oldModel = std::static_pointer_cast<Model>(it->second);
				oldModel->UpdateFrom(*freshModel);
			}
			if (rMeta.resourceType == TEXTURE)
			{
				auto freshTex = std::static_pointer_cast<Texture>(fresh);
				auto oldTex = std::static_pointer_cast<Texture>(it->second);
				oldTex->UpdateFrom(*freshTex);
			}
			if (rMeta.resourceType == AUDIO)
			{
				auto freshAudio = std::static_pointer_cast<AudioClip>(fresh);
				auto oldAudio = std::static_pointer_cast<AudioClip>(it->second);
				oldAudio->UpdateFrom(*freshAudio);
			}
			if (rMeta.resourceType == SHADER) {
				// TODO: recompile the shader and replace the existing shader id with the new one
			}
		}
		return true;
	}

	void ResourceManager::SaveIfDirty() {
		std::lock_guard<std::recursive_mutex> lock(m_mutex);
		if (!m_dbDirty) return;
		SaveResourcesDB(RESOURCE_DB_PATH);
		m_dbDirty = false;
	}

	int ResourceManager::GetRefernceCount(UID uuid)
	{
		if (m_loadedResources.count(uuid) == 0) return 0;
		return m_loadedResources[uuid]->GetReferenceCount();
	}

	void ResourceManager::RegisterResourcesOnRegistry() {
		// Registers resource types as by extension so they can be seen in inspector

		// models
		AssetRegistry::Get().RegisterMeta(".fbx", [this](const fs::path& path)->Meta* { return new ModelMeta(Json::Load<ModelMeta>(FileSystem::GetMetaPath(path, std::error_code()).string().c_str())); });

		// textures
		for (auto& ext : Texture::textureExtensions)
			AssetRegistry::Get().RegisterMeta(ext.string(), [this](const fs::path& path)->Meta* { return new TextureMeta(Json::Load<TextureMeta>(FileSystem::GetMetaPath(path, std::error_code()).string().c_str())); });

		// audios
		for (auto& ext : AudioClip::audioExtensions)
			AssetRegistry::Get().RegisterMeta(ext.string(), [this](const fs::path& path)->Meta* { return new AudioMeta(Json::Load<AudioMeta>(FileSystem::GetMetaPath(path, std::error_code()).string().c_str())); });

		// shaders
		for (auto& ext : Shader::shaderExtensions)
			AssetRegistry::Get().RegisterMeta(ext.string(), [this](const fs::path& path)->Meta* { fs::path shaderPath = path.parent_path() / path.filename().replace_extension(".shader"); return new ShaderMeta(Json::Load<ShaderMeta>(FileSystem::GetMetaPath(shaderPath, std::error_code()).string().c_str())); });

		// register the rest of resource types
	}

	std::shared_ptr<Resource> ResourceManager::RequestResource(UID id) {
		if (m_loadedResources.count(id) == 0) {
			if (m_resourceDB.count(id) == 0) return nullptr;
			ResourceMetadata rMeta = m_resourceDB[id];
			auto instantiatedRes = InstantiateResource(rMeta.libraryPath.c_str(), id, rMeta.resourceType);
			if (!instantiatedRes) return nullptr;
			m_loadedResources.emplace(id, instantiatedRes);
		}
		std::shared_ptr<Resource> res = m_loadedResources[id];
		if (!res) return nullptr;
		res->IncrementReferenceCount();
		return res;
	}

	void ResourceManager::ReleaseResource(UID id) {
		if (m_loadedResources.count(id) == 0) return;
		std::shared_ptr<Resource> res = m_loadedResources[id];
		res->DecrementReferenceCount();
		if (!res->IsLoadedToMemory()) {
			res->Release();
			m_loadedResources.erase(id);
		}
	}

	std::shared_ptr<Resource> ResourceManager::InstantiateResource(fs::path libraryFile, UID id, ResourceType type) {
		std::shared_ptr<Resource> res = nullptr;
		ModelImporter::MeshData d;
		std::shared_ptr<IndividualMesh> mesh;
		std::error_code ec;
		switch (type)
		{
		case TEXTURE:
			res = ModelImporter::DeserializeTexture(libraryFile.string());
			break;
		case MESH:
			if (!ModelImporter::ReadMeshFile(libraryFile.string(), d)) break;
			mesh = std::make_shared<IndividualMesh>(d.name, libraryFile.string());
			mesh->m_mesh = std::make_shared<Mesh>(std::move(d.vertices), std::move(d.indices), d.materialIndex, d.numberOfFaces, std::move(d.name), d.type);
			mesh->m_mesh->meshPath = FileSystem::Relative(libraryFile, ec, FileSystem::LibraryPath(ec)).generic_string();
			res = mesh;
			break;
		case MODEL:
			res = ModelImporter::DeserializeModel(libraryFile.string());
			break;
		case SHADER:
			res = Shader::FromFile(libraryFile.string());
			break;
		case SCENE:
			res = nullptr;
			break;
		case AUDIO:
			res = AudioImporter::Deserialize(libraryFile.string());
			break;
		case UNKNOWN:
		default:
			res = nullptr;
			break;
		}
		if (!res) return nullptr;
		res->SetID(id);
		res->SetType(type);
		return res;
	}

	void ResourceManager::UnregisterResource(UID id)
	{
		std::lock_guard<std::recursive_mutex> lock(m_mutex);

		auto it = m_resourceDB.find(id);
		if (it == m_resourceDB.end()) return;

		std::error_code ec;
		fs::path lib = it->second.libraryPath;

		if (!lib.empty())
		{
			fs::path folder = lib.parent_path();

			if (folder.filename() == std::to_string(id))
				fs::remove_all(folder, ec);
			else if (FileSystem::Exists(lib, ec))
				fs::remove(lib, ec);
		}

		m_resourceDB.erase(it);
		m_dbDirty = true;
	}
}