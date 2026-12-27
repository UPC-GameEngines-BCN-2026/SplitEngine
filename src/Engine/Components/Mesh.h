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

	class Mesh : public Component
	{
	public:
		Mesh() { typeId = GetTypeId<Mesh>(); }

		Mesh(std::vector<Vertex> vertices, std::vector<uint32_t> indices, int materialIndex = -1, int numberOfFaces = 0, std::string name = "Mesh", VertexLayoutType type = VertexLayoutType::Pos);
		~Mesh() = default;

		Mesh(const Mesh&) = delete;
		Mesh& operator=(const Mesh&) = delete;

		Mesh(Mesh&&) noexcept = default;
		Mesh& operator=(Mesh&&) noexcept = default;

		virtual void DrawInspectorFields() override;

		virtual bool Init() override;

		void Draw(GLenum mode = GL_TRIANGLES) const { if (geometry->gpu) geometry->gpu->Draw(mode); }

		const GPUMesh* GetGPU() const		{ return geometry->gpu.get(); }
		const GPUMesh* GetAABBGPU() const	{ return aabbGpu.get(); }

		const std::vector<Vertex>& GetVertices() const	{ return geometry->vertices; }
		const std::vector<uint32_t>& GetIndices() const { return geometry->indices; }

		const std::string& GetName() const		{ return geometry->name; }
		int GetNumberOfFaces() const			{ return geometry->numberOfFaces; }
		VertexLayoutType GetLayoutType() const	{ return geometry->layoutType; }
		int GetMaterialIndex() const			{ return materialIndex; }
		AABB GetAABB() const { return aabb; }

		void CreateAABB();
		void UpdateAABB();
		void UpdateAABBVBO();
		void SetMaterialIndex(int index) { materialIndex = index; }

		void AddMaterial(fs::path path);
		void AddMaterial(std::shared_ptr<Material> material);
		void DeleteMaterial();

		void UpdateFrom(const Mesh& other);
		bool LoadFromLibrary();
		void SetData(std::vector<Vertex> vertices, std::vector<uint32_t> indices, int materialIndex, int numberOfFaces, std::string name, VertexLayoutType type);

		std::shared_ptr<Mesh> Clone() const;

		Vector3 pickingColor;
		std::string materialPath;
		std::string meshPath;

	private:
		void Upload();

	private:
		std::shared_ptr<MeshGeometry> geometry = std::make_shared<MeshGeometry>();
		std::unique_ptr<GPUMesh> aabbGpu;  // VAO + VBO + EBO of the bounding box
		AABB aabb;
		int materialIndex = -1;

		AssetSelector materialSelector;
	};

	inline void to_json(json& j, const Mesh& m)
	{
		j = json{ {"id", m.GetId()}, {"meshPath", m.meshPath}, {"materialIndex", m.GetMaterialIndex()} };
	}

	inline void from_json(const json& j, Mesh& m)
	{
		m.SetID(j["id"]);
		m.meshPath = j.value("meshPath", "");
		m.SetMaterialIndex(j.value("materialIndex", -1));
	}
}