#pragma once

#include "AssetManager.h"
#include <cstdint>
#include <unordered_map>

#include <Utility/FileSystem.h>

namespace Engine
{
	class Model;
	class Material;

	// The materials will be stores as .mat
	class MaterialManager : public AssetManager
	{
	public:
		static MaterialManager& Get()
		{
			static MaterialManager instance;
			return instance;
		}
		MaterialManager();

		void Init() override;
		void Update(float dt) override;
		void Destroy() override;

		std::shared_ptr<Material> CreateMaterial(const fs::path path);
		void CreateModelMaterials(std::vector<std::shared_ptr<Material>>& materials, const fs::path& folder);
		fs::path SaveMaterial(Material& material, const fs::path path, bool updateLibrary = true);

		void FindMaterials();
		std::shared_ptr<Material> LoadMaterial(uint64_t id);
		std::shared_ptr<Material> LoadMaterialFromPath(const fs::path& path);
		void BindModelMaterials(const std::shared_ptr<Model>& model, const fs::path& folder);

		static fs::path ModelMaterialsFolder(const fs::path& modelPath);
		void OnAssetMoved(const fs::path& from, const fs::path& to);
		void OnAssetCopied(const fs::path& to);

		std::shared_ptr<Material> GetDefaultMaterial() const { return defaultMaterial; }

	private:
		fs::path UpdateLibrary(const Material& material);
		void PollChanges(float dt);

	private:
		std::unordered_map<uint64_t, std::filesystem::path> materialPaths;
		std::unordered_map<uint64_t, std::weak_ptr<Material>> materialCache;
		std::shared_ptr<Material> defaultMaterial;
		float pollTimer = 0.0f;
	};
}