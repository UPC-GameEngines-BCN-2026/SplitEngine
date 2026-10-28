#pragma once

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <memory>
#include <string>

#include "Vertex.h"
#include "Model.h"
#include "Mesh.h"
#include <Engine/Components/Material.h>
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