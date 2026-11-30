#include "ResourceManager.h"

bool ResourceManager::Init() {
	LoadResourcesDB(RESOURCE_DB_PATH);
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
	SaveResourcesDB();
	for (auto& res : m_loadedResources) res.second->Release();
	m_loadedResources.clear();
	m_resourceDB.clear();
}

void ResourceManager::LoadResourcesDB(fs::path dbPath) {
	auto db = Json::Load<ResourceDB>(dbPath);
	for (ResourceMetadata rMeta : db.resources) m_resourceDB.emplace(rMeta.id, rMeta);
}

void ResourceManager::SaveResourcesDB(fs::path dbPath) {
	ResourceDB db;
	db.version = 1;
	for (auto& rMeta : m_resourceDB) db.resources.push_back(rMeta.second);
	Json::Save(dbPath, db);
}

void ResourceManager::LoadNewResource(fs::path assetFile, ResourceType type) {
	Resource* res;
	fs:path libPath = "";
	switch (type)
	{
	case TEXTURE:
		res = ;
		libPath = ;
		break;
	case MESH:
		res = ;
		libPath = ;
		break;
	case MODEL:
		res = ;
		libPath = ;
		break;
	case SHADER:
		res = ;
		libPath = ;
		break;
	case SCENE:
		res = ;
		libPath = ;
		break;
	case AUDIO:
		res = ;
		libPath = ;
		break;
	case UNKNOWN:
	default:
		res = ;
		libPath = ;
		break;
	}
	ResourceMetadata rMeta;
	rMeta.id = res->GetID();
	rMeta.resourceType = type;
	rMeta.libraryPath = libPath;
	m_resourceDB.emplace(rMeta.id, rMeta);
	SaveResourcesDB();
}

Resource* ResourceManager::RequestResource(UUID id) {
	if (m_loadedResources.count(id) == 0) {
		if (m_resourceDB.count(id) == 0) return nullptr;
		ResourceMetadata rMeta = m_resourceDB[id];
		m_loadedResources.emplace(id, InstantiateResource(rMeta.libraryPath.c_str(), rMeta.resourceType));
	}
	Resource* res = m_loadedResources[id];
	res->IncrementReferenceCount();
	return res;
}

void ResourceManager::ReleaseResource(UUID id) {
	if (m_loadedResources.count(id) == 0) return;
	Resource* res = m_loadedResources[id];
	res->DecrementReferenceCount();
	if (!res->IsLoadedToMemory()) {
		res->Release();
		m_loadedResources.erase(id);
	}
}

Resource* ResourceManager::InstantiateResource(fs::path libraryFile, ResourceType type) {
	Resource* res;
	switch (type)
	{
	case TEXTURE:
		res = ;
		break;
	case MESH:
		res = ;
		break;
	case MODEL:
		res = ;
		break;
	case SHADER:
		res = ;
		break;
	case SCENE:
		res = ;
		break;
	case AUDIO:
		res = ;
		break;
	case UNKNOWN:
	default:
		res = ;
		break;
	}
	return res;
}
