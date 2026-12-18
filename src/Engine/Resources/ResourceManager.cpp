#include "ResourceManager.h"
#include <Geometry/ModelImporter.h>
#include <type_traits>
#include "Modules/Engine.h"
#include <Utility/AssetRegistry.h>
#include <Audio/AudioImporter.h>
//#include "PrintLog/Log.h"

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
	ResourceDB db;
	if (!FileSystem::Exists(path, ec))
	{
		db.version = Engine::Get().GetEngineVersion();
		Json::Save(path.string().c_str(), db);
	}
	db = Json::Load<ResourceDB>(path.string().c_str());
	for (ResourceMetadata rMeta : db.resources) m_resourceDB.emplace(rMeta.id, rMeta);
}

void ResourceManager::SaveResourcesDB(fs::path dbPath) {
	ResourceDB db;
	db.version = Engine::Get().GetEngineVersion();
	std::error_code ec;
	fs::path path = FileSystem::BasePath(ec) / dbPath;
	for (auto& rMeta : m_resourceDB) db.resources.push_back(rMeta.second);
	Json::Save(path.string().c_str(), db);
}

void ResourceManager::RegisterResource(const AssetMeta& importSettings, bool override) {
	fs::path libPath = "";
	
	if (!override) {
		std::error_code ec;
		fs::path library = FileSystem::LibraryPath(ec);
		UID id = std::visit([&](const auto& meta) { return meta.m_guid; }, importSettings);
		fs::path libDir = library / std::to_string(id);
		if (FileSystem::Exists(libDir, ec) && FileSystem::ListDirectory(libDir, ec).size() > 0) return;
	}

	std::visit([&](const auto& meta) {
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

	ResourceMetadata rMeta;
	std::visit([&](const auto& meta) {
		rMeta.id = meta.m_guid;
		rMeta.resourceType = meta.m_type;
	}, importSettings);
	
	rMeta.libraryPath = libPath.string();

	if (libPath.empty())
	{
		//std::string assetPath = std::visit([&](const auto& meta) { return meta.m_assetPath; }, importSettings);
		//LOG_WARNING("File ", assetPath, " not imported to the /Library folder");
		return;
	}

	m_resourceDB[rMeta.id] = rMeta;
	SaveResourcesDB(RESOURCE_DB_PATH);

	// if already loaded, update the pointer
	auto it = m_loadedResources.find(rMeta.id);
	if (it != m_loadedResources.end())
	{
		auto fresh = InstantiateResource(rMeta.libraryPath, rMeta.id, rMeta.resourceType);
		if (!fresh) return;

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
			auto freshAudio = std::static_pointer_cast<Texture>(fresh);
			auto oldAudio = std::static_pointer_cast<Texture>(it->second);
			oldAudio->UpdateFrom(*freshAudio);
		}
		if (rMeta.resourceType == SHADER) {
			// TODO: recompile the shader and replace the existing shader id with the new one
		}
	}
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
		auto& instantiatedRes = InstantiateResource(rMeta.libraryPath.c_str(), id, rMeta.resourceType);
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
	std::shared_ptr<Resource> res;
	switch (type)
	{
	case TEXTURE:
		res = ModelImporter::DeserializeTexture(libraryFile.string());
		break;
	case MESH:
		res = nullptr;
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
