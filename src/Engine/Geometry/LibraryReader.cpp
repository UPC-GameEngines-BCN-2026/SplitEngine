#include "LibraryReader.h"
#include <cstring>
#include <fstream>
#include <unordered_map>
#include <Components/Material.h>
#include <Modules/MaterialManager.h>
#include <Utility/Binary.h>
#include <Utility/FileSystem.h>

namespace Engine
{
	std::shared_ptr<Model> LibraryReader::DeserializeModel(const std::string& path) {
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

	std::shared_ptr<Mesh> LibraryReader::DeserializeMesh(const std::string& path)
	{
		MeshData d;
		if (!ReadMeshFile(path, d)) return nullptr;
		return std::make_shared<Mesh>(std::move(d.vertices), std::move(d.indices), d.materialIndex, d.numberOfFaces, std::move(d.name), d.type);
	}

	bool LibraryReader::ReadMeshFile(const std::string& path, MeshData& out)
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

	std::shared_ptr<Texture> LibraryReader::DeserializeTexture(const std::string& path) {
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


	std::shared_ptr<AudioClip> LibraryReader::DeserializeAudio(const std::string& path)
	{
		auto clip = std::make_shared<AudioClip>(std::filesystem::path(path).stem().string(), path);
		return clip->LoadBinary(path) ? clip : nullptr;
	}
}
