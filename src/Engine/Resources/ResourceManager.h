#pragma once

#include "Interfaces/Module.h"
#include "Resource.h"
#include "Utility/Json.h"
#include "Utility/FileSystem.h"
#include "Utility/MetaFiles/Meta.h"
#include "Utility/MetaFiles/ModelMeta.h"
#include <unordered_map>
#include <variant>

using AssetMeta = std::variant<
	Meta,
	ModelMeta
	// TextureMeta,
	// ShaderMeta,
	// AudioMeta,
	// SceneMeta,
	// ...
>;

struct ResourceMetadata
{
	UID id;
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
	static ResourceManager& Get() {
		static ResourceManager instance;
		return instance;
	}

	virtual bool Init() override;
	virtual void Start() override;
	virtual void PreUpdate(float dt) override;
	virtual void Update(float dt) override;
	virtual void PostUpdate(float dt) override;
	virtual void Destroy() override;

	template<typename T>
	std::shared_ptr<T> RequestResource(UID id);
	std::shared_ptr<Resource> RequestResource(UID uuid);
	void ReleaseResource(UID uuid);

	void RegisterResource(AssetMeta importSettings);

	int GetRefernceCount(UID uuid);

private:
	void LoadResourcesDB(fs::path dbPath);
	void SaveResourcesDB(fs::path dbPath);
	std::shared_ptr<Resource> InstantiateResource(fs::path libraryFile, UID id, ResourceType type);

private:
	const fs::path RESOURCE_DB_PATH = "/Data/Resource.db";
	std::unordered_map<UID, std::shared_ptr<Resource>> m_loadedResources;
	std::unordered_map<UID, ResourceMetadata> m_resourceDB;
};

template<typename T>
std::shared_ptr<T> ResourceManager::RequestResource(UID id)
{
	auto resource = RequestResource(id);
	return std::dynamic_pointer_cast<T>(resource);
}