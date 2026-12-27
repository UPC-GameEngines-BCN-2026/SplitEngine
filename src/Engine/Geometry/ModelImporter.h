#pragma once

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <memory>
#include <string>

#include "Vertex.h"
#include "Model.h"
#include <Components/Mesh.h>
#include <Components/Material.h>
#include <Utility/Json.h>
#include <Utility/Binary.h>
#include <Utility/MetaFiles/AssetMeta.h>

namespace Engine
{
	class ModelImporter
	{
	public:
		static ModelImporter& Get()
		{
			static ModelImporter instance;
			return instance;
		}

		ModelImporter(const ModelImporter&) = delete;
		ModelImporter& operator=(const ModelImporter&) = delete;
		~ModelImporter();

		struct lTextures {
			std::string albedo = "";
			std::string normal = "";
			std::string metallic = "";
			std::string roughness = "";
			std::string ambient = "";
			std::string emissive = "";
		};

		struct lMaterial {
			uint64_t id;
			int version = 1;
			std::string name = "";
			std::string shader = "";
			Color baseColor = Color::white;
			float metallic = 0.f;
			float roughness = 0.6f;
			lTextures textures;
		};

		struct lMesh {
			std::string mesh = "";
			std::string material = "";
		};

		struct lModel {
			int version = 1;
			std::string name = "";
			std::vector<lMesh> meshes;
			ModelNode node;
		};

		struct MeshHeader
		{
			char identifier[4] = { 'L', 'M', 'S', 'H' };
			uint32_t version = 2;
			uint32_t vertexCount = 0;
			uint32_t indexCount = 0;
			int32_t materialIndex = 0;
			int32_t numberOfFaces = 0;
			uint32_t layoutType = 0;
			uint32_t nameLength = 0;
		};

		struct TextureHeader
		{
			char identifier[4] = { 'L', 'T', 'X', 'R' };
			uint32_t version = 1;
			uint16_t width = 0;
			uint16_t height = 0;
			uint8_t channels = 4;
			uint8_t  wrap = 0;
			uint8_t  filter = 0;
			uint8_t  generateMipmaps = 1;
		};

		struct MeshData
		{
			std::vector<Vertex> vertices; std::vector<uint32_t> indices;
			int materialIndex = -1;
			int numberOfFaces = 0;
			std::string name;
			VertexLayoutType type = VertexLayoutType::Pos;
		};

		static std::string SerializeModel(const std::string& path, const UID& guid, ModelMeta& settings);
		static std::shared_ptr<Model> DeserializeModel(const std::string& path);

		static std::string SerializeMaterial(std::shared_ptr<Material> material, const std::string& filePath);
		static std::shared_ptr<Material> DeserializeMaterial(const std::string& path);

		static std::string SerializeMesh(std::shared_ptr<Mesh> mesh, const std::string& fileName);
		static std::shared_ptr<Mesh> DeserializeMesh(const std::string& path);
		static bool ReadMeshFile(const std::string& path, MeshData& out);

		static std::string SerializeTexture(const std::string& path, const UID& guid, TextureMeta settings);
		static std::shared_ptr<Texture> DeserializeTexture(const std::string& path);

		static std::shared_ptr<Model> Load(const std::string& path, const ModelMeta& settings);

		static std::string MeshRelativePath(UID directoryId, UID meshId);

	private:
		ModelImporter() = default;

		// Process the nodes (vertices) of the mesh
		static ModelNode ProcessNode(const aiNode* node, float parentFactor, std::vector<float>& meshFactors);

		// Recieves the information of the vertices & the faces of the mesh
		static std::shared_ptr<Mesh> ProcessMesh(const aiMesh* mesh, float scale = 1.f);

		// Search the material of the model
		static std::shared_ptr<Material> ProcessMaterial(const aiScene* scene, const aiMaterial* material, const std::filesystem::path&);
		static Matrix4x4 ToMatrix(const aiMatrix4x4& matrix);

		static std::string ToLower(std::string s);
		static std::string FindByName(const fs::path dir, const std::string& materialName, const std::vector<std::string>& suffixes);
	};

	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(ModelImporter::lTextures, albedo, normal, metallic, roughness, ambient, emissive);
	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(ModelImporter::lMaterial, id, version, name, shader, baseColor, metallic, roughness, textures);
	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(ModelImporter::lMesh, mesh, material);
	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(ModelImporter::lModel, version, name, meshes, node);
}