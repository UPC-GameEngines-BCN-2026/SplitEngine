#pragma once

#include "Modules/Module.h"
#include "Resource.h"
#include "Utility/Json.h"
#include "Utility/FileSystem.h"
#include <unordered_map>
#include <mutex>
#include <functional>

namespace Engine
{
	struct ResourceMetadata
	{
		UID id = 0;
		std::string libraryPath;
		ResourceType resourceType;
		int64_t sourceTime = 0;
		uint64_t sourceSize = 0;
	};
	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(struct ResourceMetadata, id, libraryPath, resourceType, sourceTime, sourceSize);

	struct ResourceDB
	{
		int version;
		std::vector<ResourceMetadata> resources;
	};
	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(struct ResourceDB, version, resources);

	class ResourceManager : public Module
	{
	public:
		static ResourceManager& Get() { return *Instance; }

		using Importer = std::function<std::string(AssetMeta&)>;
		static void RegisterImporter(ResourceType type, Importer importer) { s_importers[(int)type] = std::move(importer); }

		ResourceManager() { Instance = this; }
		~ResourceManager() { if (Instance == this) Instance = nullptr; }

		virtual bool Init() override;
		virtual void Destroy() override;

		template<typename T>
		std::shared_ptr<T> RequestResource(UID id);
		std::shared_ptr<Resource> RequestResource(UID uuid);
		void ReleaseResource(UID uuid);

		bool RegisterResource(AssetMeta& importSettings, bool override = true);
		void SaveIfDirty();

		int GetRefernceCount(UID uuid);

		void RegisterResourcesOnRegistry();
		void UnregisterResource(UID id);

	private:
		void LoadResourcesDB(fs::path dbPath);
		void SaveResourcesDB(fs::path dbPath);
		std::shared_ptr<Resource> InstantiateResource(fs::path libraryFile, UID id, ResourceType type);

	private:
		const fs::path RESOURCE_DB_PATH = "Library/Resource.db";

		std::unordered_map<UID, std::shared_ptr<Resource>> m_loadedResources;
		std::unordered_map<UID, ResourceMetadata> m_resourceDB;

		inline static ResourceManager* Instance = nullptr;

		mutable std::recursive_mutex m_mutex;
		bool m_dbDirty = false;
		inline static std::unordered_map<int, Importer> s_importers;
	};

	template<typename T>
	std::shared_ptr<T> ResourceManager::RequestResource(UID id)
	{
		auto resource = RequestResource(id);
		return std::dynamic_pointer_cast<T>(resource);
	}
}