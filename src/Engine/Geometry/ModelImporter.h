#pragma once

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <memory>
#include <string>

#include "Vertex.h"
#include "Model.h"
#include "Mesh.h"
#include <Components/Material.h>
#include <filesystem>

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
		std::string diffuse = "";
		std::string normal = "";
		std::string metallic = "";
		std::string roughness = "";
		std::string ambient = "";
		std::string emissive = "";

		NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(class lTextures, diffuse, normal, metallic, roughness, ambient, emissive);
	};

	struct lMaterial {
		int version = 0;
		std::string shader = "";
		Vector4 baseColor = Vector4::zero;
		float metallic = 0.f;
		float roughness = 0.f;
		lTextures textures;

		NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(class lMaterial, version, shader, baseColor, metallic, roughness, textures);
	};

	struct lMesh {
		std::string mesh = "";
		std::string material = "";

		NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(class lMesh, mesh, material);
	};

	struct lModel {
		int version = 0;
		std::string name = "";
		std::vector<lMesh> meshes;

		NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(class lModel, version, name, meshes);
	};

	static const std::string& SerializeModel(const std::string& path, const std::string& newPath);
	static std::shared_ptr<Model> DeserializeModel(const std::string& path);

	static const std::string& SerializeMaterial(std::shared_ptr<Material> material);
	static std::shared_ptr<Material> DeserializeMaterial(const std::string& path);

	static const std::string& SerializeMesh(std::shared_ptr<Mesh> mesh);
	static std::shared_ptr<Mesh> DeserializeMesh(const std::string& path);

	static const std::string& SerializeTexture(std::shared_ptr<Texture> texture);
	static std::shared_ptr<Texture> DeserializeTexture(const std::string& path);

	static std::shared_ptr<Model> Load(const std::string& path);

private:
	ModelImporter() = default;

	// Process the nodes (vertices) of the mesh
	static ModelNode ProcessNode(const aiNode* node);

	// Recieves the information of the vertices & the faces of the mesh
	static std::shared_ptr<Mesh> ProcessMesh(const aiMesh* mesh);

	// Search the material of the model
	static std::shared_ptr<Material> ProcessMaterial(const aiScene* scene, const aiMaterial* material, const std::filesystem::path&);
	static Matrix4x4 ToMatrix(const aiMatrix4x4& matrix);
};