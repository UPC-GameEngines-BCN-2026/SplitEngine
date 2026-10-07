#include "ModelImporter.h"
#include <PrintLog/Log.h>

Assimp::Importer importer;

ModelImporter::~ModelImporter() {}

std::shared_ptr<Model> ModelImporter::Load(const std::string& path)
{
	const aiScene* scene = importer.ReadFile(path, aiProcess_Triangulate | aiProcess_FlipUVs | aiProcess_CalcTangentSpace);
	if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode)
	{
		LOG_ERROR("Assimp Error: ", importer.GetErrorString());
		return nullptr;
	}
	std::shared_ptr<Model> model = std::make_shared<Model>();
	model->path = path;

	for (unsigned int i = 0; i < scene->mNumMeshes; ++i)
		model->meshes.push_back(ProcessMesh(scene->mMeshes[i]));

	for (unsigned int i = 0; i < scene->mNumMaterials; ++i)
		model->textures.push_back(ProcessMaterial(scene->mMaterials[i], "Assets/Meshes/images.png"));

	model->node = ProcessNode(scene->mRootNode);

	LOG("Model with path: ", path, " loaded");

	return model;
}

ModelNode ModelImporter::ProcessNode(const aiNode* node)
{
	ModelNode modelNode;
	modelNode.name = node->mName.C_Str();
	modelNode.transform = ToMatrix(node->mTransformation);

	for (unsigned int i = 0; i < node->mNumMeshes; ++i)
		modelNode.meshIndices.push_back(static_cast<int>(node->mMeshes[i]));

	for (unsigned int i = 0; i < node->mNumChildren; ++i)
		modelNode.children.push_back(ProcessNode(node->mChildren[i]));

	return modelNode;
}

std::shared_ptr<Mesh> ModelImporter::ProcessMesh(const aiMesh* mesh)
{
	std::vector<Vertex> vertices;
	std::vector<uint32_t> indices;
	vertices.reserve(mesh->mNumVertices);

	for (unsigned int i = 0; i < mesh->mNumVertices; ++i)
	{
		Vertex v{};
		v.position = { mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z };

		if (mesh->HasNormals())			v.normal	= { mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z };
		if (mesh->mTextureCoords[0])	v.uv		= { mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y };
		if (mesh->mTangents)			v.tangent	= { mesh->mTangents[i].x, mesh->mTangents[i].y, mesh->mTangents[i].z };

		vertices.push_back(v);
	}

	for (unsigned int i = 0; i < mesh->mNumFaces; ++i)
		for (unsigned int j = 0; j < mesh->mFaces[i].mNumIndices; ++j)
			indices.push_back(mesh->mFaces[i].mIndices[j]);

	return std::make_shared<Mesh>(std::move(vertices), std::move(indices), mesh->mMaterialIndex);
}

std::shared_ptr<Texture> ModelImporter::ProcessMaterial(const aiMaterial* material, const std::string& path = "")
{
	//if (material->GetTextureCount(aiTextureType_DIFFUSE) == 0) return nullptr;

	//aiString file;
	//material->GetTexture(aiTextureType_DIFFUSE, 0, &file);
	
	std::shared_ptr<Texture> texture = std::make_shared<Texture>();
	if (!texture->Load(path)) return nullptr;

	return texture;
}

Matrix4x4 ModelImporter::ToMatrix(const aiMatrix4x4& matrix)
{
	Matrix4x4 r;

	r.m[0][0] = matrix.a1;
	r.m[0][1] = matrix.a2;
	r.m[0][2] = matrix.a3;
	r.m[0][3] = matrix.a4;

	r.m[1][0] = matrix.b1;
	r.m[1][1] = matrix.b2;
	r.m[1][2] = matrix.b3;
	r.m[1][3] = matrix.b4;

	r.m[2][0] = matrix.c1;
	r.m[2][1] = matrix.c2;
	r.m[2][2] = matrix.c3;
	r.m[2][3] = matrix.c4;

	r.m[3][0] = matrix.d1;
	r.m[3][1] = matrix.d2;
	r.m[3][2] = matrix.d3;
	r.m[3][3] = matrix.d4;

	return r;
}