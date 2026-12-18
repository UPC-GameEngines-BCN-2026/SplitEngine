#pragma once
#include <memory>
#include <vector>
#include <Geometry/Vertex.h>
#include "Utility/Json.h"
#include "Utility/FileSystem.h"
#include "Component/Component.h"
#include "Utility/AABB.h"
#include <Render/GPUMesh.h>
/*Engine should not include Editor classes*/ #include "../Editor/Widgets/AssetSelector.h"

namespace Engine
{
	using namespace Editor;

	class Material;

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

		void Draw(GLenum mode = GL_TRIANGLES) const { if (gpu) gpu->Draw(mode); }

		const GPUMesh* GetGPU() const { return gpu.get(); }
		const GPUMesh* GetAABBGPU() const { return aabbGpu.get(); }

		const std::vector<Vertex>& GetVertices() const { return vertices; }
		const std::vector<uint32_t>& GetIndices() const { return indices; }

		const std::string& GetName() const { return meshName; }
		int GetNumberOfFaces() const { return numberOfFaces; }
		int GetMaterialIndex() const { return materialIndex; }
		VertexLayoutType GetLayoutType() const { return layoutType; }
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

		Vector3 pickingColor;
		std::string materialPath;
		std::string meshPath;

	private:
		void Upload();

	private:
		VertexLayout m_vertexLayout{};
		VertexLayoutType layoutType = VertexLayoutType::Pos;

		std::vector<Vertex> vertices;
		std::vector<uint32_t> indices;

		AABB aabb;

		std::unique_ptr<GPUMesh> gpu;      // VAO + VBO + EBO of the mesh
		std::unique_ptr<GPUMesh> aabbGpu;  // VAO + VBO + EBO of the bounding box

		std::string meshName;
		int materialIndex = -1;
		int numberOfFaces = 0;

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