#pragma once
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <memory>
#include <string>
#include <vector>
#include <Geometry/LibraryFormat.h>
#include <Geometry/Model.h>
#include <Geometry/Mesh.h>
#include <Components/Material.h>
#include <Utility/MetaFiles/AssetMeta.h>

namespace Editor
{
	using namespace Engine;

	class ModelImporter
	{
	public:
		static std::string SerializeModel(const std::string& path, const UID& guid, ModelMeta& settings);
		static std::shared_ptr<Model> Load(const std::string& path, const ModelMeta& settings);

	private:
		static std::string SerializeMesh(std::shared_ptr<Mesh> mesh, const std::string& fileName);
		static ModelNode ProcessNode(const aiNode* node, float parentFactor, std::vector<float>& meshFactors);
		static std::shared_ptr<Mesh> ProcessMesh(const aiMesh* mesh, float scale = 1.f);
		static std::shared_ptr<Material> ProcessMaterial(const aiScene* scene, const aiMaterial* material, const std::filesystem::path&);
		static Matrix4x4 ToMatrix(const aiMatrix4x4& matrix);
		static std::string ToLower(std::string s);
		static std::string FindByName(const fs::path dir, const std::string& materialName, const std::vector<std::string>& suffixes);
	};
}
