#pragma once

#include "Interfaces/Module.h"
#include "Resource.h"
#include "Utility/Json.h"
#include "Utility/FileSystem.h"
#include <unordered_map>

struct ResourceMetadata
{
	UUID id;
	std::string libraryPath;
	ResourceType resourceType;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(struct ResourceMetadata, id, libraryPath, resourceType);

struct ResourceDB
{
	int version;
	std::vector<ResourceMetadata> resources;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(struct ResourceDB, version, resources);

class ResourceManager : public Module
{
public:
	virtual bool Init() override;
	virtual void Start() override;
	virtual void PreUpdate(float dt) override;
	virtual void Update(float dt) override;
	virtual void PostUpdate(float dt) override;
	virtual void Destroy() override;

	Resource* RequestResource(UUID uuid);
	void ReleaseResource(UUID uuid);

	void LoadNewResource(fs::path assetFile, ResourceType type);

private:
	void LoadResourcesDB(fs::path dbPath);
	void SaveResourcesDB(fs::path dbPath);
	Resource* InstantiateResource(fs::path libraryFile, ResourceType type);

private:
	const fs::path RESOURCE_DB_PATH = "/Data/Resource.db";
	std::unordered_map<UUID, Resource*> m_loadedResources;
	std::unordered_map<UUID, ResourceMetadata> m_resourceDB;
};
