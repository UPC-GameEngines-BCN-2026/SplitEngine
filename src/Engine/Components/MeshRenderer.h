#pragma once
#include <memory>
#include <vector>
#include "Component/Component.h"
#include "Math/Matrix4x4.h"
#include <Geometry/Mesh.h>
#include <Components/MeshFilter.h>
#include <Components/Material.h>
#include <Utility/Json.h>
#include <Modules/MaterialManager.h>
#include <Render/GPUMesh.h>
#include "Utility/AssetSelector.h"
#include <GameObject/GameObject.h>
#include <Math/Bounds.h>

namespace Engine
{
	class MeshRenderer : public Component
	{
	public:
		MeshRenderer();

		virtual void DrawInspectorFields() override;
		bool Init() override;
		virtual void Render(const Matrix4x4& view, const Matrix4x4& projection, const std::shared_ptr<Frustum> frustum) override;
		virtual void Destroy() override;

		void AddMesh(const fs::path& path);
		void AddModel(const fs::path& path);
		void DeleteModel(const fs::path& path = "");
		std::vector<uint64_t> GetImportedRootIds() const;

		int  AddMaterial(const std::shared_ptr<Material>& m);
		void ReplaceMaterial(int slot, const std::shared_ptr<Material>& m);
		void AssignMaterialToAll(const std::shared_ptr<Material>& m);
		void AssignMaterialToMesh(Mesh& mesh, const std::shared_ptr<Material>& m);
		void SetMaterial(const std::shared_ptr<Material>& m);
		const Material& GetMaterial() const;

		std::shared_ptr<Mesh> GetMesh() const;
		void SetMesh(const std::shared_ptr<Mesh>& mesh, const std::shared_ptr<Material>& material);
		void AddImportedRoot(const std::shared_ptr<GameObject>& go) { importedRoots.push_back(go); }

		bool IsModel() const { return GetMesh() != nullptr; }

		GPUMesh* GetPrimitive();
		void DrawGeometry();
		bool HasGeometry() { return IsModel() || GetPrimitive() != nullptr; }
		void RebuildPrimitive() { primitive.reset(); }

		void CreateAABB();
		void UpdateAABB();
		void UpdateAABBVBO();
		AABB GetAABB() const { return aabb; }
		const GPUMesh* GetAABBGPU() const { return aabbGpu.get(); }
		Bounds GetWorldBounds() const;

		bool DrawsVertexNormals()   const { return drawNormalsVertices; }
		bool DrawsTriangleNormals() const { return drawNormalsTriangles; }
		bool DrawsAABB()            const { return drawAABB; }

	private:
		std::vector<std::shared_ptr<GameObject>> importedRoots;
		std::unique_ptr<GPUMesh> primitive;

		AssetSelector modelSelector;
		AssetSelector materialSelector;
		mutable std::weak_ptr<MeshFilter> filter;
		std::unique_ptr<GPUMesh> aabbGpu;
		AABB aabb;
		bool drawNormalsVertices = false;
		bool drawNormalsTriangles = false;
		bool drawAABB = false;

	public:
		fs::path modelPath = "";

		std::vector<std::shared_ptr<Material>> materials;

		std::vector<GLfloat> verticesList;
		std::vector<GLint> indicesList;

		std::vector<uint64_t> importedRootIds;
	};

	inline void to_json(json& j, const MeshRenderer& r)
	{
		std::error_code ec;
		fs::path library = FileSystem::LibraryPath(ec);
		j["modelPath"] = r.modelPath.empty() ? "" : FileSystem::Relative(r.modelPath, ec, library).string();
		j["importedRoots"] = r.GetImportedRootIds();
	}

	inline void from_json(const json& j, MeshRenderer& r)
	{
		std::error_code ec;
		fs::path library = FileSystem::LibraryPath(ec);
		std::string relative = j.value("modelPath", "");
		r.modelPath = relative.empty() ? "" : (library / relative).string();
		r.importedRootIds = j.value("importedRoots", std::vector<uint64_t>{});
		if (uint64_t old = j.value("importedRoot", 0ull)) r.importedRootIds.push_back(old);
	}
}