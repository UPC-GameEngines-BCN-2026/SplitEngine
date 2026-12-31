#include "Mesh.h"
#include <PrintLog/Log.h>
#include <Geometry/LibraryReader.h>

namespace Engine
{
	Mesh::Mesh(std::vector<Vertex> vertices, std::vector<uint32_t> indices, int materialIndex, int numberOfFaces, std::string name, VertexLayoutType type)
	{
		SetData(std::move(vertices), std::move(indices), materialIndex, numberOfFaces, std::move(name), type);
	}

	bool Mesh::Init()
	{
		if (geometry->vertices.empty() && (meshPath.empty() || !LoadFromLibrary()))
		{
			LOG_ERROR("Could not load mesh file: ", meshPath);
			return false;
		}
		if (!geometry->gpu) Upload();
		return true;
	}

	void Mesh::Upload()
	{
		geometry->gpu = std::make_unique<GPUMesh>(geometry->vertices, geometry->indices, geometry->layout);
	}

	void Mesh::UpdateFrom(const Mesh& other)
	{
		geometry->vertices		= other.geometry->vertices;
		geometry->indices		= other.geometry->indices;
		geometry->numberOfFaces = other.geometry->numberOfFaces;
		geometry->name			= other.geometry->name;
		geometry->layoutType	= other.geometry->layoutType;
		geometry->layout		= other.geometry->layout;

		materialIndex = other.materialIndex;
		materialPath = other.materialPath;
		meshPath = other.meshPath;

		Upload();
	}

	bool Mesh::LoadFromLibrary()
	{
		std::error_code ec;
		fs::path library = FileSystem::LibraryPath(ec);
		if (ec || meshPath.empty()) return false;

		MeshData d;
		if (!LibraryReader::ReadMeshFile((library / meshPath).string(), d)) return false;
		SetData(std::move(d.vertices), std::move(d.indices), materialIndex, d.numberOfFaces, std::move(d.name), d.type);
		return true;
	}

	void Mesh::SetData(std::vector<Vertex> vertices, std::vector<uint32_t> indices, int materialIndex, int numberOfFaces, std::string name, VertexLayoutType type)
	{
		geometry = std::make_shared<MeshGeometry>();
		geometry->vertices = std::move(vertices);
		geometry->indices = std::move(indices);
		geometry->numberOfFaces = numberOfFaces;
		geometry->name = std::move(name);
		geometry->layoutType = type;
		geometry->layout = Vertex::MakeLayout(type);
		this->materialIndex = materialIndex;
	}
}
