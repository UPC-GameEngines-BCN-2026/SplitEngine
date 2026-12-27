#include "ModelImporter.h"
#include <PrintLog/Log.h>
#include <cfloat>

namespace Engine
{
	static void CountMeshUsers(const aiNode* n, std::vector<int>& uses)
	{
		for (unsigned i = 0; i < n->mNumMeshes; ++i) ++uses[n->mMeshes[i]];
		for (unsigned i = 0; i < n->mNumChildren; ++i) CountMeshUsers(n->mChildren[i], uses);
	}

	static bool IsPivotHelper(const aiNode* n) { return std::strstr(n->mName.C_Str(), "_$AssimpFbx$_") != nullptr; }

	static void BakeMayaPivots(const aiScene* scene, aiNode* node, const std::vector<int>& uses, bool parentIsHelper = false)
	{
		const bool isHelper = IsPivotHelper(node);

		if (isHelper && !parentIsHelper)
		{
			aiVector3D rotationPivot(0, 0, 0);
			aiNode* current = node;
			while (current && IsPivotHelper(current))
			{
				const char* name = current->mName.C_Str();
				if (std::strstr(name, "_RotationPivot") && !std::strstr(name, "Inverse"))
					rotationPivot = aiVector3D(current->mTransformation.a4, current->mTransformation.b4, current->mTransformation.c4);
				current = (current->mNumChildren == 1) ? current->mChildren[0] : nullptr;
			}

			bool ok = current && current->mNumMeshes > 0 && rotationPivot.SquareLength() > 1e-12f;
			if (ok) for (unsigned i = 0; i < current->mNumMeshes; ++i) if (uses[current->mMeshes[i]] != 1) ok = false;

			if (ok)
			{
				for (unsigned i = 0; i < current->mNumMeshes; ++i)
				{
					aiMesh* mesh = scene->mMeshes[current->mMeshes[i]];
					for (unsigned v = 0; v < mesh->mNumVertices; ++v) mesh->mVertices[v] -= rotationPivot;
				}

				aiMatrix4x4 t, tInv;
				aiMatrix4x4::Translation(rotationPivot, t);
				aiMatrix4x4::Translation(-rotationPivot, tInv);

				current->mTransformation = current->mTransformation * t;
				for (unsigned i = 0; i < current->mNumChildren; ++i)
					current->mChildren[i]->mTransformation = tInv * current->mChildren[i]->mTransformation;
			}
		}

		if (node)
			for (unsigned i = 0; i < node->mNumChildren; ++i)
				BakeMayaPivots(scene, node->mChildren[i], uses, isHelper);
	}

	static float GetMetersPerUnit(const aiScene* scene)
	{
		double cm = 1.0;
		float cmF = 1.0f;
		if (scene->mMetaData && !scene->mMetaData->Get("UnitScaleFactor", cm) && scene->mMetaData->Get("UnitScaleFactor", cmF))
			cm = cmF;
		return static_cast<float>(cm * 0.01);
	}

	static bool IsBlenderScale(const Vector3& s)
	{
		return std::abs(s.x - 100.f) < 1e-2f && std::abs(s.y - 100.f) < 1e-2f && std::abs(s.z - 100.f) < 1e-2f;
	}

	static Assimp::Importer importer;

	ModelImporter::~ModelImporter() {}

	std::string ModelImporter::SerializeModel(const std::string& path, const UID& guid, ModelMeta& settings)
	{
		auto model = Load(path, settings);
		if (!model) return "";
		MaterialManager::Get().CreateModelMaterials(model->materials, MaterialManager::ModelMaterialsFolder(path));

		fs::path p(path);
		std::error_code ec;
		fs::path library = FileSystem::LibraryPath(ec);
		fs::path assets = FileSystem::AssetsPath(ec);
		if (ec) return "";

		fs::path directory = library / std::to_string(guid);
		fs::remove_all(directory, ec);
		FileSystem::CrateDirIfNotExists(directory, ec);
		if (ec) return "";

		settings.meshesId.resize(model->meshes.size(), 0);
		for (auto& id : settings.meshesId)
			if (id == 0) id = ID::GetID();

		fs::path newPath = directory / p.filename().replace_extension(".model");

		lModel lmodel;
		lmodel.version = 1;
		lmodel.name = p.stem().string();
		lmodel.meshes.reserve(model->meshes.size());
		lmodel.node = model->node;

		const fs::path meshFolder = FileSystem::MeshFolderFor(fs::absolute(p));
		fs::remove_all(meshFolder, ec);
		fs::create_directories(meshFolder, ec);
		if (ec) return "";
		std::unordered_set<std::string> usedNames;

		for (size_t i = 0; i < model->meshes.size(); ++i)
		{
			const auto& mesh = model->meshes[i];
			if (!mesh) continue;

			int materialIndex = mesh->GetMaterialIndex();
			std::shared_ptr<Material> material;
			if (materialIndex >= 0 && materialIndex < static_cast<int>(model->materials.size())) material = model->materials[materialIndex];

			lMesh lmesh;
			const std::string relative = MeshRelativePath(guid, settings.meshesId[i]);
			std::string meshPath = SerializeMesh(mesh, (library / relative).string());
			if (meshPath.empty()) return "";
			lmesh.mesh = relative;

			std::string base = mesh->GetName().empty() ? "Mesh" : FileSystem::SanitizeFileName(mesh->GetName());
			std::string name = base;
			for (int n = 1; !usedNames.insert(FileSystem::ToLower(name)).second; ++n)
				name = base + "_" + std::to_string(n);

			MeshMeta meshMeta(settings.meshesId[i]);
			Json::Save((meshFolder / FileSystem::FromUtf8(name + ".mesh")).string().c_str(), meshMeta);

			if (ec) return "";

			if (material)
			{
				//std::string materialPath = SerializeMaterial(material, (directory / ("material_" + std::to_string(materialIndex) + ".material")).string());
				std::string materialPath = material->assetPath.string();
				if (materialPath.empty()) return "";
				//lmesh.material = FileSystem::Relative(materialPath, ec, library).string();
				lmesh.material = FileSystem::Relative(materialPath, ec, assets).string();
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

		auto model = std::make_shared<Model>(fs::path(path).stem().string(), path);
		model->node = lmodel.node;
		std::error_code ec;
		fs::path assets = FileSystem::AssetsPath(ec);
		fs::path library = FileSystem::LibraryPath(ec);
		if (ec) return nullptr;

		std::unordered_map<std::string, int> byPath;

		for (int i = 0; i < lmodel.meshes.size(); ++i) {
			const lMesh& lmesh = lmodel.meshes[i];
			auto mesh = DeserializeMesh((library / lmesh.mesh).string());
			if (!mesh) return nullptr;

			mesh->meshPath = lmesh.mesh;
			model->meshes.push_back(mesh);

			if (lmesh.material.empty())
			{
				mesh->SetMaterialIndex(-1);
				continue;
			}

			auto [it, inserted] = byPath.try_emplace(lmesh.material, (int)model->materials.size());
			if (inserted)
			{
				auto material = MaterialManager::Get().LoadMaterialFromPath(assets / lmesh.material);//DeserializeMaterial((library / lmesh.material).string());
				if (!material) return nullptr;
				model->materials.push_back(material);
			}
			mesh->SetMaterialIndex(it->second);
			mesh->materialPath = (assets / lmesh.material).string();
		}

		return model;
	}

	std::string ModelImporter::SerializeMaterial(std::shared_ptr<Material> material, const std::string& filePath)
	{
		if (!material) return "";
		std::error_code ec;
		fs::path library = FileSystem::LibraryPath(ec);
		if (ec) return "";

		fs::path directory = library / "Materials";
		FileSystem::CrateDirIfNotExists(directory, ec);
		if (ec) return "";

		fs::path newPath = directory / (material->name + ".material");

		lMaterial lmaterial;
		lmaterial.id = material->GetId();
		lmaterial.version = 1;
		lmaterial.name = material->name;
		lmaterial.shader = material->shader;
		lmaterial.baseColor = material->baseColor;
		lmaterial.metallic = material->metallic;
		lmaterial.roughness = material->roughness;

		auto serializeTextureSlot = [&](TextureType type, std::string& destination) -> bool {
			TextureSlot& slot = material->Slot(type);
			if (!slot.texture || !slot.texture->IsValid()) return true;
			std::string texturePath = "";//SerializeTexture(slot.texture);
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
		material->SetID(lmaterial.id);
		material->name = lmaterial.name;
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
			//material->Slot(type).SetTexture(DeserializeTexture(absolutePath.string()));
			};

		loadTextureSlot(TextureType::Diffuse, lmaterial.textures.albedo);
		loadTextureSlot(TextureType::Normal, lmaterial.textures.normal);
		loadTextureSlot(TextureType::Metallic, lmaterial.textures.metallic);
		loadTextureSlot(TextureType::Roughness, lmaterial.textures.roughness);
		loadTextureSlot(TextureType::Ambient, lmaterial.textures.ambient);
		loadTextureSlot(TextureType::Emissive, lmaterial.textures.emissive);

		return material;
	}

	std::string ModelImporter::SerializeMesh(std::shared_ptr<Mesh> mesh, const std::string& fileName)
	{
		if (!mesh) return "";
		std::error_code ec;
		fs::path library = FileSystem::LibraryPath(ec);
		if (ec) return "";

		/*fs::path directory = library / "Meshes";
		FileSystem::CrateDirIfNotExists(directory, ec);
		if (ec) return "";*/

		fs::path newPath = fileName;//directory / (fileName + ".mesh");

		MeshHeader header;
		const auto& vertices = mesh->GetVertices();
		header.vertexCount = static_cast<uint32_t>(vertices.size());

		const auto& indices = mesh->GetIndices();
		header.indexCount = static_cast<uint32_t>(indices.size());
		header.materialIndex = mesh->GetMaterialIndex();
		header.numberOfFaces = mesh->GetNumberOfFaces();

		const std::string& meshName = mesh->GetName();
		header.layoutType = static_cast<uint32_t>(mesh->GetLayoutType());
		header.nameLength = static_cast<uint32_t>(meshName.size());

		std::ofstream file(newPath, std::ios::binary);

		if (!file.is_open()) return "";
		if (!Binary::Write(file, header)) return "";
		if (!meshName.empty() && !Binary::WriteArray(file, meshName.data(), meshName.size())) return "";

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

	std::shared_ptr<Mesh> ModelImporter::DeserializeMesh(const std::string& path)
	{
		MeshData d;
		if (!ReadMeshFile(path, d)) return nullptr;
		return std::make_shared<Mesh>(std::move(d.vertices), std::move(d.indices), d.materialIndex, d.numberOfFaces, std::move(d.name), d.type);
	}

	bool ModelImporter::ReadMeshFile(const std::string& path, MeshData& out)
	{
		std::ifstream file(path, std::ios::binary);
		if (!file.is_open()) return false;

		MeshHeader header;
		if (!Binary::Read(file, header)) return false;

		if (std::memcmp(header.identifier, "LMSH", 4) != 0) return false;
		if (header.version != 2) return false;
		if (header.nameLength > 1024) return false;
		if (header.vertexCount > 10000000 || header.indexCount > 30000000) return false;

		std::string name(header.nameLength, '\0');
		if (!name.empty() && !Binary::ReadArray(file, name.data(), name.size())) return false;

		std::vector<Vertex> vertices(header.vertexCount);
		for (Vertex& vertex : vertices)
		{
			if (!Binary::Read(file, vertex.position.x)) return false;
			if (!Binary::Read(file, vertex.position.y)) return false;
			if (!Binary::Read(file, vertex.position.z)) return false;

			if (!Binary::Read(file, vertex.normal.x)) return false;
			if (!Binary::Read(file, vertex.normal.y)) return false;
			if (!Binary::Read(file, vertex.normal.z)) return false;

			if (!Binary::Read(file, vertex.uv.x)) return false;
			if (!Binary::Read(file, vertex.uv.y)) return false;

			if (!Binary::Read(file, vertex.tangent.x)) return false;
			if (!Binary::Read(file, vertex.tangent.y)) return false;
			if (!Binary::Read(file, vertex.tangent.z)) return false;
		}

		std::vector<uint32_t> indices(header.indexCount);
		if (!indices.empty()) if (!Binary::ReadArray(file, indices.data(), indices.size())) return false;
		for (uint32_t index : indices) if (index >= vertices.size()) return false;

		out.name = std::move(name);
		out.indices = std::move(indices);
		out.vertices = std::move(vertices);
		out.materialIndex = header.materialIndex;
		out.numberOfFaces = header.numberOfFaces;
		out.type = static_cast<VertexLayoutType>(header.layoutType);

		return true;
	}

	std::string ModelImporter::SerializeTexture(const std::string& path, const UID& guid, TextureMeta settings) {
		std::vector<unsigned char> pixels;
		int w = 0, h = 0;
		if (!Texture::DecodeImage(path, settings, pixels, w, h)) return "";
		if (w <= 0 || h <= 0 || w > 65535 || h > 65535) return "";

		std::error_code ec;
		fs::path library = FileSystem::LibraryPath(ec);
		if (ec) return "";

		fs::path directory = library / std::to_string(guid);
		FileSystem::CrateDirIfNotExists(directory, ec);
		if (ec) return "";

		fs::path filename = fs::path(path).filename();
		filename.replace_extension(".tex");
		fs::path newPath = directory / filename;
		fs::path tmpPath = newPath;
		tmpPath += ".tmp";

		TextureHeader header;
		header.width = static_cast<uint16_t>(w);
		header.height = static_cast<uint16_t>(h);
		header.channels = 4;
		header.wrap = static_cast<uint8_t>(settings.Wrap);
		header.filter = static_cast<uint8_t>(settings.Filter);
		header.generateMipmaps = settings.generateMipmaps ? 1 : 0;

		std::ofstream file(tmpPath, std::ios::binary);
		if (!file.is_open()) return "";
		if (!Binary::Write(file, header)) return "";
		if (!Binary::WriteArray(file, pixels.data(), pixels.size())) return "";

		file.close();
		if (file.fail()) return "";

		fs::rename(tmpPath, newPath, ec);
		if (ec) { fs::remove(tmpPath, ec); return ""; }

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

		TextureMeta settings;
		settings.Wrap = static_cast<TextureWrap>(header.wrap);
		settings.Filter = static_cast<TextureFilter>(header.filter);
		settings.generateMipmaps = header.generateMipmaps != 0;

		auto texture = std::make_shared<Texture>(fs::path(path).stem().string(), path);
		if (!texture->LoadRaw(header.width, header.height, header.channels, pixels.data(), settings)) return nullptr;

		return texture;
	}

	std::shared_ptr<Model> ModelImporter::Load(const std::string& meshPath, const ModelMeta& settings)
	{
		importer.FreeScene();

		unsigned int flags = aiProcess_Triangulate | aiProcess_SortByPType;

		if (settings.flipUVs)               flags |= aiProcess_FlipUVs;
		if (settings.calcTangents)          flags |= aiProcess_CalcTangentSpace;
		if (settings.joinIdenticalVertices) flags |= aiProcess_JoinIdenticalVertices;
		if (settings.mergeMeshes)           flags |= aiProcess_OptimizeMeshes | aiProcess_OptimizeGraph;
		if (settings.generateNormals)       flags |= settings.smoothNormals ? aiProcess_GenSmoothNormals : aiProcess_GenNormals;

		const aiScene* scene = importer.ReadFile(meshPath, flags);

		if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode)
		{
			LOG_ERROR("Assimp Error: ", importer.GetErrorString());
			return nullptr;
		}
		std::shared_ptr<Model> model = std::make_shared<Model>(fs::path(meshPath).stem().string(), meshPath);

		// To detect the textures inside this same folder
		const fs::path dir = fs::path(meshPath).parent_path();

		if (settings.centerPivots)
		{
			std::vector<int> uses(scene->mNumMeshes, 0);
			CountMeshUsers(scene->mRootNode, uses);
			BakeMayaPivots(scene, const_cast<aiNode*>(scene->mRootNode), uses);
		}

		if (settings.importMaterials)
			for (unsigned int i = 0; i < scene->mNumMaterials; ++i)
				model->materials.push_back(ProcessMaterial(scene, scene->mMaterials[i], dir));

		const float unit = GetMetersPerUnit(scene) * settings.scale;
		std::vector<float> meshFactors(scene->mNumMeshes, unit);
		model->node = ProcessNode(scene->mRootNode, unit, meshFactors);

		for (unsigned int i = 0; i < scene->mNumMeshes; ++i)
			model->meshes.push_back(ProcessMesh(scene->mMeshes[i], meshFactors[i]));

		LOG("Model with path '", meshPath, "' loaded successfully");

		return model;
	}

	std::string ModelImporter::MeshRelativePath(UID directoryId, UID meshId)
	{
		return (fs::path(std::to_string(directoryId)) / (std::to_string(meshId) + ".mesh")).generic_string();
	}

	ModelNode ModelImporter::ProcessNode(const aiNode* node, float parentFactor, std::vector<float>& meshFactors)
	{
		aiMatrix4x4 chain;
		while (IsPivotHelper(node) && node->mNumMeshes == 0 && node->mNumChildren == 1)
		{
			chain = chain * node->mTransformation;
			node = node->mChildren[0];
		}

		ModelNode modelNode;
		modelNode.name = node->mName.C_Str();

		Vector3 p, s; 
		Quaternion r;
		ToMatrix(chain * node->mTransformation).Decompose(p, r, s);

		float factor = parentFactor;
		if (IsBlenderScale(s)) { factor *= 100.f; s = { 1.f, 1.f, 1.f }; }

		p = { p.x * parentFactor, p.y * parentFactor, p.z * parentFactor };
		modelNode.transform = Matrix4x4::TRS(p, r, s);

		for (unsigned i = 0; i < node->mNumMeshes; ++i)
		{
			meshFactors[node->mMeshes[i]] = factor;
			modelNode.meshIndices.push_back(static_cast<int>(node->mMeshes[i]));
		}

		for (unsigned i = 0; i < node->mNumChildren; ++i)
			modelNode.children.push_back(ProcessNode(node->mChildren[i], factor, meshFactors));

		return modelNode;
	}

	std::shared_ptr<Mesh> ModelImporter::ProcessMesh(const aiMesh* mesh, float scale)
	{
		std::vector<Vertex> vertices;
		std::vector<uint32_t> indices;
		vertices.reserve(mesh->mNumVertices);


		VertexLayoutType type = VertexLayoutType::Pos;
		if (mesh->HasNormals()) type = VertexLayoutType::PosN;
		if (mesh->HasNormals() && mesh->HasTextureCoords(0)) type = VertexLayoutType::PosNUV;

		for (unsigned int i = 0; i < mesh->mNumVertices; ++i)
		{
			Vertex v{};
			v.position = { mesh->mVertices[i].x * scale, mesh->mVertices[i].y * scale, mesh->mVertices[i].z * scale };

			if (mesh->HasNormals())			v.normal = { mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z };
			if (mesh->mTextureCoords[0])	v.uv = { mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y };
			if (mesh->mTangents)			v.tangent = { mesh->mTangents[i].x, mesh->mTangents[i].y, mesh->mTangents[i].z };

			vertices.push_back(v);
		}

		for (unsigned int i = 0; i < mesh->mNumFaces; ++i)
			for (unsigned int j = 0; j < mesh->mFaces[i].mNumIndices; ++j)
				indices.push_back(mesh->mFaces[i].mIndices[j]);

		return std::make_shared<Mesh>(std::move(vertices), std::move(indices), mesh->mMaterialIndex, mesh->mNumFaces, mesh->mName.C_Str(), type);
	}

	std::shared_ptr<Material> ModelImporter::ProcessMaterial(const aiScene* scene, const aiMaterial* material, const std::filesystem::path& dir)
	{
		std::shared_ptr<Material> mat = std::make_shared<Material>();

		mat->name = material->GetName().C_Str();

		struct SlotMap
		{
			TextureType type;
			std::vector<aiTextureType> assimp;
			std::vector<std::string> suffixes;
		};

		// Sets which assimp fills each slot
		static const SlotMap map[] =
		{
			{ TextureType::Diffuse,		{ aiTextureType_BASE_COLOR, aiTextureType_DIFFUSE},	 {"basecolor", "albedo", "diffuse", "color"}},
			{ TextureType::Normal,		{ aiTextureType_NORMALS, aiTextureType_HEIGHT},		 {"normal"}},
			{ TextureType::Metallic,	{ aiTextureType_METALNESS, aiTextureType_SPECULAR }, {"metallic", "metalness"}},
			{ TextureType::Roughness,	{ aiTextureType_DIFFUSE_ROUGHNESS },				 {"roughness"}},
			{ TextureType::Ambient,		{ aiTextureType_AMBIENT_OCCLUSION,
										  aiTextureType_AMBIENT, aiTextureType_LIGHTMAP },	 {"occlusion", "ao"}},
			{ TextureType::Emissive,	{ aiTextureType_EMISSIVE },							 {"emissive", "emission"}},
		};

		std::error_code fec;
		const fs::path assetsRoot = FileSystem::AssetsPath(fec);

		auto findByFilename = [&](const fs::path& root, const fs::path& filename) -> fs::path
			{
				std::error_code ec;
				if (root.empty() || !fs::exists(root, ec)) return {};
				const std::string target = ToLower(filename.string());

				for (fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, ec), end;
					!ec && it != end; it.increment(ec))
				{
					if (it->is_regular_file(ec) && ToLower(it->path().filename().string()) == target)
						return it->path();
				}
				return {};
			};

		for (const auto& entry : map)
		{
			TextureSlot& slot = mat->Slot(entry.type);

			std::string found;

			for (aiTextureType type : entry.assimp)
			{
				if (material->GetTextureCount(type) == 0) continue;

				aiString file;
				if (material->GetTexture(type, 0, &file) != AI_SUCCESS || file.length == 0) continue;

				if (scene->GetEmbeddedTexture(file.C_Str()))
				{
					LOG_ERROR("Embedded textures not done yet: ", file.C_Str());
					continue;
				}

				// Make the path relative to the model folder
				std::string relativePath = file.C_Str();
				std::replace(relativePath.begin(), relativePath.end(), '\\', '/');

				fs::path path = fs::path(relativePath);
				if (path.is_relative()) path = dir / path;
				path = path.lexically_normal();

				if (fs::exists(path))
				{
					found = path.string();
					break;
				}

				fs::path alt = dir / path.filename();
				if (fs::exists(alt))
				{
					found = alt.string();
					break;
				}

				fs::path byName = findByFilename(assetsRoot, path.filename());
				if (!byName.empty())
				{
					found = byName.string();
					break;
				}
			}

			//if (found.empty()) LOG_ERROR("mat '", mat->name, "' slot ", (int)entry.type, ": nothing found");
			if (found.empty()) found = FindByName(dir, mat->name, entry.suffixes);
			if (!found.empty()) slot.SetPath(found);
		}

		aiColor3D color(1.0f, 1.0f, 1.0f);
		if (material->Get(AI_MATKEY_COLOR_DIFFUSE, color) == AI_SUCCESS)
		{
			mat->baseColor.r = color.r;
			mat->baseColor.g = color.g;
			mat->baseColor.b = color.b;
		}

		return mat;
	}

	std::string ModelImporter::ToLower(std::string s)
	{
		std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return (char)std::tolower(c); });
		return s;
	}

	std::string ModelImporter::FindByName(const fs::path dir, const std::string& materialName, const std::vector<std::string>& suffixes)
	{
		static const char* extensions[] = { ".png", ".jpg", ".tga", ".jpeg", ".bmp" };
		const std::string lowerMaterial = ToLower(materialName);

		for (const auto& folder : { dir, dir / "Textures", dir / "textures", dir / "Materials" })
		{
			std::error_code ec;
			if (!fs::exists(folder, ec)) continue;

			for (const auto& e : fs::directory_iterator(folder, ec))
			{
				if (!e.is_regular_file()) continue;

				std::string extension = ToLower(e.path().extension().string());
				if (std::find(std::begin(extensions), std::end(extensions), extension) == std::end(extensions)) continue;

				std::string stem = ToLower(e.path().stem().string());
				if (stem.rfind(lowerMaterial, 0) != 0) continue;

				for (const auto& s : suffixes)
					if (stem.find(s) != std::string::npos)
						return e.path().string();
			}
		}
		return "";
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
}