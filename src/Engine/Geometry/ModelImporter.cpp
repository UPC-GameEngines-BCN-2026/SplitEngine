#include "ModelImporter.h"
#include <PrintLog/Log.h>

Assimp::Importer importer;

ModelImporter::~ModelImporter() {}

const std::string& ModelImporter::SerializeModel(const std::string& path, const std::string& newPath) {
	std::shared_ptr<Model> model = Load(path);
	lModel lmodel;
	for (int i = 0; i < model->meshes.size(); i++) {
		std::shared_ptr<Mesh> mesh = model->meshes[i];
		std::shared_ptr<Material> material;
		if (i < model->materials.size()) material = model->materials[i];
		else material = model->materials[model->materials.size()-1];
		lMesh lmesh;
		lmesh.mesh = SerializeMesh(mesh);
		lmesh.material = SerializeMaterial(material);
		lmodel.meshes.push_back(lmesh);
	}
	//Json::Save(newPath.c_str(), lmodel);
	return newPath;
}

std::shared_ptr<Model> ModelImporter::DeserializeModel(const std::string& path) {
	std::shared_ptr<Model> model = std::make_shared<Model>();
	
	return model;
}

const std::string& ModelImporter::SerializeMaterial(std::shared_ptr<Material> material) {
	return "";
}

std::shared_ptr<Material> ModelImporter::DeserializeMaterial(const std::string& path) {
	std::shared_ptr<Material> material = std::make_shared<Material>();

	return material;
}

const std::string& ModelImporter::SerializeMesh(std::shared_ptr<Mesh> mesh) {
	return "";
}

std::shared_ptr<Mesh> ModelImporter::DeserializeMesh(const std::string& path) {
	std::shared_ptr<Mesh> mesh = std::make_shared<Mesh>();

	return mesh;
}

const std::string& ModelImporter::SerializeTexture(std::shared_ptr<Texture> texture) {
	return "";
}

std::shared_ptr<Texture> ModelImporter::DeserializeTexture(const std::string& path) {
	std::shared_ptr<Texture> texture = std::make_shared<Texture>();

	return texture;
}

std::shared_ptr<Model> ModelImporter::Load(const std::string& meshPath)
{
	const aiScene* scene = importer.ReadFile(meshPath, aiProcess_Triangulate | aiProcess_FlipUVs | aiProcess_CalcTangentSpace);
	if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode)
	{
		LOG_ERROR("Assimp Error: ", importer.GetErrorString());
		return nullptr;
	}
	std::shared_ptr<Model> model = std::make_shared<Model>();
	model->path = meshPath;

	// Temporal to detect temporally de textures inside this same folder
	const std::filesystem::path dir = std::filesystem::path(meshPath).parent_path();

	for (unsigned int i = 0; i < scene->mNumMeshes; ++i)
		model->meshes.push_back(ProcessMesh(scene->mMeshes[i]));

	for (unsigned int i = 0; i < scene->mNumMaterials; ++i)
	{
		auto& m = ProcessMaterial(scene, scene->mMaterials[i], dir);
		if (m) model->materials.push_back(m);
	}

	model->node = ProcessNode(scene->mRootNode);

	LOG("Model with path '", meshPath, "' loaded successfully");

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

	float bbMinX = 0, bbMinY = 0, bbMinZ = 0, bbMaxX = 0, bbMaxY = 0, bbMaxZ = 0;

	for (unsigned int i = 0; i < mesh->mNumVertices; ++i)
	{
		Vertex v{};
		v.position = { mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z };

		if (mesh->HasNormals())			v.normal	= { mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z };
		if (mesh->mTextureCoords[0])	v.uv		= { mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y };
		if (mesh->mTangents)			v.tangent	= { mesh->mTangents[i].x, mesh->mTangents[i].y, mesh->mTangents[i].z };

		vertices.push_back(v);

		//bounding box calculation
		if (v.position.x < bbMinX) bbMinX = v.position.x;
		if (v.position.x > bbMaxX) bbMaxX = v.position.x;

		if (v.position.y < bbMinY) bbMinY = v.position.y;
		if (v.position.y > bbMaxY) bbMaxY = v.position.y;

		if (v.position.z < bbMinZ) bbMinZ = v.position.z;
		if (v.position.z > bbMaxZ) bbMaxZ = v.position.z;
	}

	//bounding box vertices
	AABB aabb;
	std::vector<Vector3> bVertices(8);

	bVertices[0] = Vector3(bbMinX, bbMinY, bbMinZ);
	bVertices[1] = Vector3(bbMaxX, bbMinY, bbMinZ);
	bVertices[2] = Vector3(bbMaxX, bbMaxY, bbMinZ);
	bVertices[3] = Vector3(bbMinX, bbMaxY, bbMinZ);
	bVertices[4] = Vector3(bbMinX, bbMinY, bbMaxZ);
	bVertices[5] = Vector3(bbMaxX, bbMinY, bbMaxZ);
	bVertices[6] = Vector3(bbMaxX, bbMaxY, bbMaxZ);
	bVertices[7] = Vector3(bbMinX, bbMaxY, bbMaxZ);

	aabb.SetVertices(bVertices);


	for (unsigned int i = 0; i < mesh->mNumFaces; ++i)
		for (unsigned int j = 0; j < mesh->mFaces[i].mNumIndices; ++j)
			indices.push_back(mesh->mFaces[i].mIndices[j]);

	return std::make_shared<Mesh>(std::move(vertices), std::move(indices), mesh->mMaterialIndex, mesh->mNumFaces, mesh->mName.C_Str(),aabb);
}

std::shared_ptr<Material> ModelImporter::ProcessMaterial(const aiScene* scene, const aiMaterial* material, const std::filesystem::path& dir)
{
	std::shared_ptr<Material> mat = std::make_shared<Material>();

	mat->name = material->GetName().C_Str();

	// Sets which assimp fills each slot
	static const struct { TextureType type; aiTextureType assimp; } map[] =
	{
		{ TextureType::Diffuse,		aiTextureType_BASE_COLOR },
		{ TextureType::Normal,		aiTextureType_NORMALS },
		{ TextureType::Metallic,	aiTextureType_METALNESS },
		{ TextureType::Roughness,	aiTextureType_DIFFUSE_ROUGHNESS },
		{ TextureType::Ambient,		aiTextureType_AMBIENT_OCCLUSION },
		{ TextureType::Emissive,	aiTextureType_EMISSIVE },
	};

	int entries = 0;
	for (const auto& entry : map)
	{
		TextureSlot& slot = mat->Slot(entry.type);

		// If the slot has a value or no texture is detected in the fbx skip
		if (!slot.path.empty() || material->GetTextureCount(entry.assimp) == 0) continue;

		aiString file;

		// Gets the texture 0 of that type
		material->GetTexture(entry.assimp, 0, &file);

		if (file.length == 0)
		{
			LOG_ERROR("Material '", mat->name, "' has an empty texture path");
			continue;
		}

		// IDK if embedded textures will need to be added, but just in case, it is prepared
		if (scene->GetEmbeddedTexture(file.C_Str()))
		{
			LOG_ERROR("Embedded textures not done yet: ", file.C_Str());
			continue;
		}

		// Make the path relative to the model folder
		std::string relativePath = file.C_Str();
		std::replace(relativePath.begin(), relativePath.end(), '\\', '/');

		std::filesystem::path path = std::filesystem::path(relativePath);
		if (path.is_relative()) path = dir / path;
		path = path.lexically_normal();

		// If the path in the model does not exist skip
		if (!std::filesystem::exists(path))
		{
			LOG_ERROR("Texture '", mat->name, "' not found: ", path.string());
			continue;
		}

		// Set the path to load the texture immediately
		slot.SetPath(path.string());
		entries++;
	}

	if (entries == 0) return nullptr;

	aiColor3D color(1.0f, 1.0f, 1.0f);
	if (material->Get(AI_MATKEY_COLOR_DIFFUSE, color) == AI_SUCCESS)
	{
		mat->baseColor.r = color.r;
		mat->baseColor.g = color.g;
		mat->baseColor.b = color.b;
	}

	return mat;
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