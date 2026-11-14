#include "ModelImporter.h"
#include <PrintLog/Log.h>

Assimp::Importer importer;

ModelImporter::~ModelImporter() {}

std::string ModelImporter::SerializeModel(const std::string& path) {
	auto model = Load(path);
	if (!model) return "";

	fs::path p(path);
	std::error_code ec;
	fs::path library = FileSystem::LibraryPath(ec);
	if (ec) return "";

	fs::path directory = library / "Models";
	FileSystem::CrateDirIfNotExists(directory, ec);
	if (ec) return "";

	fs::path newPath = directory / p.filename().replace_extension(".model");

	lModel lmodel;
	lmodel.version = 1;
	lmodel.name = p.stem().string();
	lmodel.meshes.reserve(model->meshes.size());
	lmodel.node = model->node;

	for (const auto& mesh : model->meshes)
	{
		if (!mesh) continue;
		int materialIndex = mesh->GetMaterialIndex();
		std::shared_ptr<Material> material;
		if (materialIndex >= 0 && materialIndex < static_cast<int>(model->materials.size())) material = model->materials[materialIndex];

		lMesh lmesh;
		std::string meshPath = SerializeMesh(mesh);
		if (meshPath.empty()) return "";
		lmesh.mesh = FileSystem::Relative(meshPath, ec, library).string();
		if (ec) return "";

		if (material)
		{
			std::string materialPath = SerializeMaterial(material);
			if (materialPath.empty()) return "";
			lmesh.material = FileSystem::Relative(materialPath, ec, library).string();
			if (ec) return "";
		}
		lmodel.meshes.push_back(std::move(lmesh));
	}
	Json::Save(newPath.string().c_str(), lmodel);
	return newPath.string();
}

std::shared_ptr<Model> ModelImporter::DeserializeModel(const std::string& path) {
	lModel lmodel;
	lmodel = Json::Load<lModel>(path.c_str());

	auto model = std::make_shared<Model>();
	model->path = path;
	model->node = lmodel.node;
	std::error_code ec;
	fs::path library = FileSystem::LibraryPath(ec);
	if (ec) return nullptr;

	for (int i = 0; i < lmodel.meshes.size(); ++i) {
		const lMesh& lmesh = lmodel.meshes[i];
		auto mesh = DeserializeMesh((library / lmesh.mesh).string());
		if (!mesh) return nullptr;

		model->meshes.push_back(mesh);

		if (lmesh.material.empty()) {
			mesh->SetMaterialIndex(-1);
			continue;
		}
		else mesh->SetMaterialIndex(i);

		auto materialPath = (library / lmesh.material).string();
		auto material = DeserializeMaterial(materialPath);
		if (!material) return nullptr;

		mesh->materialPath = materialPath;

		model->materials.push_back(material);
	}

	return model;
}

std::string ModelImporter::SerializeMaterial(std::shared_ptr<Material> material) {
	if (!material) return "";
	std::error_code ec;
	fs::path library = FileSystem::LibraryPath(ec);
	if (ec) return "";

	fs::path directory = library / "Materials";
	FileSystem::CrateDirIfNotExists(directory, ec);
	if (ec) return "";

	fs::path newPath = directory / (material->name + ".material");

	lMaterial lmaterial;
	lmaterial.version = 1;
	lmaterial.shader = material->shader;
	lmaterial.baseColor = material->baseColor;
	lmaterial.metallic = material->metallic;
	lmaterial.roughness = material->roughness;

	auto serializeTextureSlot = [&](TextureType type, std::string& destination) -> bool {
		TextureSlot& slot = material->Slot(type);
		if (!slot.texture || !slot.texture->IsValid()) return true;
		std::string texturePath = SerializeTexture(slot.texture);
		if (texturePath.empty()) return false;
		destination = FileSystem::Relative(texturePath, ec, library).string();
		switch (type)
		{
		case TextureType::Diffuse:   lmaterial.textures.albedo = destination;    break;
		case TextureType::Normal:    lmaterial.textures.normal = destination;    break;
		case TextureType::Metallic:  lmaterial.textures.metallic = destination;  break;
		case TextureType::Roughness: lmaterial.textures.roughness = destination; break;
		case TextureType::Ambient:   lmaterial.textures.ambient = destination;   break;
		case TextureType::Emissive:  lmaterial.textures.emissive = destination;  break;
		default: break;
		}
		return !ec;
	};

	if (!serializeTextureSlot(TextureType::Diffuse, material->Slot(TextureType::Diffuse).path)) return "";
	if (!serializeTextureSlot(TextureType::Normal, material->Slot(TextureType::Normal).path)) return "";
	if (!serializeTextureSlot(TextureType::Metallic, material->Slot(TextureType::Metallic).path)) return "";
	if (!serializeTextureSlot(TextureType::Roughness, material->Slot(TextureType::Roughness).path)) return "";
	if (!serializeTextureSlot(TextureType::Ambient, material->Slot(TextureType::Ambient).path)) return "";
	if (!serializeTextureSlot(TextureType::Emissive, material->Slot(TextureType::Emissive).path)) return "";

	Json::Save(newPath.string().c_str(), lmaterial);
	return newPath.string();
}

std::shared_ptr<Material> ModelImporter::DeserializeMaterial(const std::string& path) {
	lMaterial lmaterial;
	lmaterial = Json::Load<lMaterial>(path.c_str());

	auto material = std::make_shared<Material>();
	material->shader = lmaterial.shader;
	material->baseColor = lmaterial.baseColor;
	material->metallic = lmaterial.metallic;
	material->roughness = lmaterial.roughness;

	std::error_code ec;
	fs::path library = FileSystem::LibraryPath(ec);
	if (ec) return nullptr;

	auto loadTextureSlot = [&](TextureType type, const std::string& texturePath) {
		if (texturePath.empty()) return;
		fs::path absolutePath = library / texturePath;
		material->Slot(type).SetPath(absolutePath.string());
		material->Slot(type).SetTexture(DeserializeTexture(absolutePath.string()));
	};

	loadTextureSlot(TextureType::Diffuse, lmaterial.textures.albedo);
	loadTextureSlot(TextureType::Normal, lmaterial.textures.normal);
	loadTextureSlot(TextureType::Metallic, lmaterial.textures.metallic);
	loadTextureSlot(TextureType::Roughness, lmaterial.textures.roughness);
	loadTextureSlot(TextureType::Ambient, lmaterial.textures.ambient);
	loadTextureSlot(TextureType::Emissive, lmaterial.textures.emissive);

	return material;
}

std::string ModelImporter::SerializeMesh(std::shared_ptr<Mesh> mesh) {
	if (!mesh) return "";
	std::error_code ec;
	fs::path library = FileSystem::LibraryPath(ec);
	if (ec) return "";

	fs::path directory = library / "Meshes";
	FileSystem::CrateDirIfNotExists(directory, ec);
	if (ec) return "";

	fs::path newPath = directory / (mesh->GetName() + ".mesh");

	MeshHeader header;
	const auto& vertices = mesh->GetVertices();
	header.vertexCount = static_cast<uint32_t>(vertices.size());
	const auto& indices = mesh->GetIndices();
	header.indexCount = static_cast<uint32_t>(indices.size());
	header.materialIndex = mesh->GetMaterialIndex();
	header.numberOfFaces = mesh->GetNumberOfFaces();

	std::ofstream file(newPath, std::ios::binary);

	if (!file.is_open()) return "";
	if (!Binary::Write(file, header)) return "";

	for (const Vertex& vertex : vertices)
	{
		if (!Binary::Write(file, vertex.position.x)) return "";
		if (!Binary::Write(file, vertex.position.y)) return "";
		if (!Binary::Write(file, vertex.position.z)) return "";
		if (!Binary::Write(file, vertex.normal.x)) return "";
		if (!Binary::Write(file, vertex.normal.y)) return "";
		if (!Binary::Write(file, vertex.normal.z)) return "";
		if (!Binary::Write(file, vertex.uv.x)) return "";
		if (!Binary::Write(file, vertex.uv.y)) return "";
		if (!Binary::Write(file, vertex.tangent.x)) return "";
		if (!Binary::Write(file, vertex.tangent.y)) return "";
		if (!Binary::Write(file, vertex.tangent.z)) return "";
	}

	if (!indices.empty()) if (!Binary::WriteArray(file, indices.data(), indices.size())) return "";
	
	file.close();
	return newPath.string();
}

std::shared_ptr<Mesh> ModelImporter::DeserializeMesh(const std::string& path) {
	std::ifstream file(path, std::ios::binary);
	if (!file.is_open()) return nullptr;

	MeshHeader header;
	if (!Binary::Read(file, header)) return nullptr;

	if (std::memcmp(header.identifier, "LMSH", 4) != 0) return nullptr;
	if (header.version != 1) return nullptr;
	if (header.vertexCount > 10000000 || header.indexCount > 30000000) return nullptr;

	std::vector<Vertex> vertices(header.vertexCount);
	for (Vertex& vertex : vertices)
	{
		if (!Binary::Read(file, vertex.position.x)) return nullptr;
		if (!Binary::Read(file, vertex.position.y)) return nullptr;
		if (!Binary::Read(file, vertex.position.z)) return nullptr;
		if (!Binary::Read(file, vertex.normal.x)) return nullptr;
		if (!Binary::Read(file, vertex.normal.y)) return nullptr;
		if (!Binary::Read(file, vertex.normal.z)) return nullptr;
		if (!Binary::Read(file, vertex.uv.x)) return nullptr;
		if (!Binary::Read(file, vertex.uv.y)) return nullptr;
		if (!Binary::Read(file, vertex.tangent.x)) return nullptr;
		if (!Binary::Read(file, vertex.tangent.y)) return nullptr;
		if (!Binary::Read(file, vertex.tangent.z)) return nullptr;
	}

	std::vector<uint32_t> indices(header.indexCount);
	if (!indices.empty()) if (!Binary::ReadArray(file, indices.data(), indices.size())) return nullptr;

	for (uint32_t index : indices) if (index >= vertices.size()) return nullptr;

	std::vector<Vector3> bbox(8);
	float bbMinX = 0, bbMinY = 0, bbMinZ = 0, bbMaxX = 0, bbMaxY = 0, bbMaxZ = 0;

	for (unsigned int i = 0; i < header.vertexCount; ++i)
	{
		Vertex v = vertices[i];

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
	bbox[0] = Vector3(bbMinX, bbMinY, bbMinZ);
	bbox[1] = Vector3(bbMaxX, bbMinY, bbMinZ);
	bbox[2] = Vector3(bbMaxX, bbMaxY, bbMinZ);
	bbox[3] = Vector3(bbMinX, bbMaxY, bbMinZ);
	bbox[4] = Vector3(bbMinX, bbMinY, bbMaxZ);
	bbox[5] = Vector3(bbMaxX, bbMinY, bbMaxZ);
	bbox[6] = Vector3(bbMaxX, bbMaxY, bbMaxZ);
	bbox[7] = Vector3(bbMinX, bbMaxY, bbMaxZ);

	return std::make_shared<Mesh>(std::move(vertices), std::move(indices), header.materialIndex, header.numberOfFaces, fs::path(path).stem().string(), bbox);
}

std::string ModelImporter::SerializeTexture(std::shared_ptr<Texture> texture) {
	///*
	if (!texture || !texture->IsValid()) return "";
	if (texture->width <= 0 || texture->height <= 0) return "";
	if (texture->width > 65535 || texture->height > 65535) return "";
	if (texture->channels < 1 || texture->channels > 4) return "";
	//*/
	std::error_code ec;
	fs::path library = FileSystem::LibraryPath(ec);
	if (ec) return "";

	fs::path directory = library / "Textures";
	FileSystem::CrateDirIfNotExists(directory, ec);
	if (ec) return "";

	fs::path filename = fs::path(texture->path).filename();
	filename.replace_extension(".tex");

	fs::path newPath = directory / filename;
	///*
	TextureHeader header;
	header.width = static_cast<uint16_t>(texture->width);
	header.height = static_cast<uint16_t>(texture->height);
	header.channels = texture->channels;

	size_t dataSize = static_cast<size_t>(header.width) * header.height * header.channels;
	std::vector<unsigned char> pixels(dataSize);

	GLint previousTexture = 0;
	glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);
	glBindTexture(GL_TEXTURE_2D, texture->GetID());

	GLenum format;
	switch (header.channels)
	{
		case 1: format = GL_RED; break;
		case 2: format = GL_RG; break;
		case 3: format = GL_RGB; break;
		case 4: format = GL_RGBA; break;
		default: glBindTexture(GL_TEXTURE_2D, previousTexture); return "";
	}

	GLint previousPackAlignment;
	glGetIntegerv(GL_PACK_ALIGNMENT, &previousPackAlignment);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);

	glGetTexImage(GL_TEXTURE_2D, 0, format, GL_UNSIGNED_BYTE, pixels.data());
	glBindTexture(GL_TEXTURE_2D, previousTexture);

	glPixelStorei(GL_PACK_ALIGNMENT, previousPackAlignment);

	std::ofstream file(newPath, std::ios::binary);
	if (!file.is_open()) return "";

	if (!Binary::Write(file, header)) return "";

	if (!Binary::WriteArray(file, pixels.data(), pixels.size())) return "";

	file.close();
	//*/
	//FileSystem::Copy(texture->path, newPath);
	return newPath.string();
}

std::shared_ptr<Texture> ModelImporter::DeserializeTexture(const std::string& path) {
	std::ifstream file(path, std::ios::binary);
	if (!file.is_open()) return nullptr;

	TextureHeader header;

	if (!Binary::Read(file, header)) return nullptr;
	if (std::memcmp(header.identifier, "LTXR", 4) != 0) return nullptr;
	if (header.version != 1) return nullptr;
	if (header.width == 0 || header.height == 0) return nullptr;
	if (header.channels < 1 || header.channels > 4) return nullptr;

	size_t dataSize = static_cast<size_t>(header.width) * header.height * header.channels;
	std::vector<unsigned char> pixels(dataSize);

	if (!Binary::ReadArray(file, pixels.data(), pixels.size())) return nullptr;
	if (file.peek() != EOF) return nullptr;

	auto texture = std::make_shared<Texture>();
	if (!texture->LoadRaw(header.width, header.height, header.channels, pixels.data())) return nullptr;
	texture->path = path;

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

	std::vector<Vector3> bbox(8);
	float bbMinX = 0, bbMinY = 0, bbMinZ = 0, bbMaxX = 0, bbMaxY = 0, bbMaxZ = 0;

	VertexLayoutType type = VertexLayoutType::Pos;
	if (mesh->HasNormals()) type = VertexLayoutType::PosN;
	if (mesh->HasNormals() && mesh->HasTextureCoords(0)) type = VertexLayoutType::PosNUV;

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
	bbox[0] = Vector3(bbMinX, bbMinY, bbMinZ);
	bbox[1] = Vector3(bbMaxX, bbMinY, bbMinZ);
	bbox[2] = Vector3(bbMaxX, bbMaxY, bbMinZ);
	bbox[3] = Vector3(bbMinX, bbMaxY, bbMinZ);
	bbox[4] = Vector3(bbMinX, bbMinY, bbMaxZ);
	bbox[5] = Vector3(bbMaxX, bbMinY, bbMaxZ);
	bbox[6] = Vector3(bbMaxX, bbMaxY, bbMaxZ);
	bbox[7] = Vector3(bbMinX, bbMaxY, bbMaxZ);


	for (unsigned int i = 0; i < mesh->mNumFaces; ++i)
		for (unsigned int j = 0; j < mesh->mFaces[i].mNumIndices; ++j)
			indices.push_back(mesh->mFaces[i].mIndices[j]);

	return std::make_shared<Mesh>(std::move(vertices), std::move(indices), mesh->mMaterialIndex, mesh->mNumFaces, mesh->mName.C_Str(), bbox, type);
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
	r.m[1][0] = matrix.a2; 
	r.m[2][0] = matrix.a3; 
	r.m[3][0] = matrix.a4;

	r.m[0][1] = matrix.b1; 
	r.m[1][1] = matrix.b2; 
	r.m[2][1] = matrix.b3; 
	r.m[3][1] = matrix.b4;

	r.m[0][2] = matrix.c1; 
	r.m[1][2] = matrix.c2; 
	r.m[2][2] = matrix.c3; 
	r.m[3][2] = matrix.c4;

	r.m[0][3] = matrix.d1; 
	r.m[1][3] = matrix.d2; 
	r.m[2][3] = matrix.d3; 
	r.m[3][3] = matrix.d4;

	return r;
}