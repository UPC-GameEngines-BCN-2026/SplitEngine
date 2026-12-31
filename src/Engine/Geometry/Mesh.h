#pragma once
#include <memory>
#include <vector>
#include <Geometry/Vertex.h>
#include "Utility/Json.h"
#include "Utility/FileSystem.h"
#include "Component/Component.h"
#include "Utility/AABB.h"
#include <Render/GPUMesh.h>
#include <Utility/IAsset.h>
#include "Utility/AssetSelector.h"

namespace Engine
{
	class Material;

	struct MeshGeometry
	{
		std::vector<Vertex> vertices;
		std::vector<uint32_t> indices;
		VertexLayout layout{};
		VertexLayoutType layoutType = VertexLayoutType::Pos;
		std::string name;
		int numberOfFaces = 0;
		std::unique_ptr<GPUMesh> gpu;
	};

	class Mesh
	{
	public:
		Mesh() = default;
		Mesh(std::vector<Vertex> vertices, std::vector<uint32_t> indices, int materialIndex = -1, int numberOfFaces = 0, std::string name = "Mesh", VertexLayoutType type = VertexLayoutType::Pos);

		Mesh(const Mesh&) = delete;
		Mesh& operator=(const Mesh&) = delete;

		bool Init();

		void Draw(GLenum mode = GL_TRIANGLES) const { if (geometry->gpu) geometry->gpu->Draw(mode); }

		const GPUMesh* GetGPU() const					{ return geometry->gpu.get(); }
		const std::vector<Vertex>& GetVertices() const	{ return geometry->vertices; }
		const std::vector<uint32_t>& GetIndices() const { return geometry->indices; }
		const std::string& GetName() const				{ return geometry->name; }
		int GetNumberOfFaces() const					{ return geometry->numberOfFaces; }
		VertexLayoutType GetLayoutType() const			{ return geometry->layoutType; }
		int GetMaterialIndex() const					{ return materialIndex; }
		void SetMaterialIndex(int index)				{ materialIndex = index; }
		void SetName(const std::string& name)			{ geometry->name = name; }

		void UpdateFrom(const Mesh& other);
		bool LoadFromLibrary();
		void SetData(std::vector<Vertex> vertices, std::vector<uint32_t> indices, int materialIndex, int numberOfFaces, std::string name, VertexLayoutType type);

		Vector3 pickingColor;
		std::string materialPath;
		std::string meshPath;

	private:
		void Upload();

		std::shared_ptr<MeshGeometry> geometry = std::make_shared<MeshGeometry>();
		int materialIndex = -1;
	};
}
