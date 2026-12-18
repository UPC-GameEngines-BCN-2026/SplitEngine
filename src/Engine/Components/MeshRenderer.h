#pragma once
#include <memory>
#include <vector>
#include "Component/Component.h"
#include "Math/Matrix4x4.h"
#include <Components/Mesh.h>
#include <Components/Material.h>
#include <Utility/Json.h>
#include <Modules/MaterialManager.h>
#include <Render/GPUMesh.h>
/*Engine should not include Editor classes*/ #include "../Editor/Widgets/AssetSelector.h"
#include <GameObject/GameObject.h>
#include <Math/Bounds.h>

namespace Engine
{
	using namespace Editor;

	class MeshRenderer : public Component
	{
	public:
		MeshRenderer();

		virtual void DrawInspectorFields() override;
		bool Init() override;
		virtual void Render(const Matrix4x4& view, const Matrix4x4& projection, const std::shared_ptr<Frustum> frustum) override;
		virtual void Destroy() override;

		void AddModel(const fs::path& path);
		void DeleteModel(const fs::path& path = "");
		std::vector<uint64_t> GetImportedRootIds() const;

		int  AddMaterial(const std::shared_ptr<Material>& m);
		void ReplaceMaterial(int slot, const std::shared_ptr<Material>& m);
		void AssignMaterialToAll(const std::shared_ptr<Material>& m);
		void AssignMaterialToMesh(Mesh& mesh, const std::shared_ptr<Material>& m);
		const Material& GetMaterial(const Mesh& mesh) const;

		const std::vector<std::shared_ptr<Mesh>>& GetMeshes() const { return meshes; }
		bool IsModel() const { return !meshes.empty(); }

		GPUMesh* GetPrimitive();
		void DrawGeometry();
		bool HasGeometry() { return IsModel() || GetPrimitive() != nullptr; }
		void RebuildPrimitive() { primitive.reset(); }

		void UpdateAABB();
		Bounds GetWorldBounds() const;

		bool DrawsVertexNormals()   const { return drawNormalsVertices; }
		bool DrawsTriangleNormals() const { return drawNormalsTriangles; }
		bool DrawsAABB()            const { return drawAABB; }

	private:
		std::vector<std::shared_ptr<GameObject>> importedRoots;
		std::unique_ptr<GPUMesh> primitive;

		AssetSelector modelSelector;
		bool drawNormalsVertices = false;
		bool drawNormalsTriangles = false;
		bool drawAABB = false;

	public:
		fs::path modelPath = "";

		std::vector<std::shared_ptr<Mesh>> meshes;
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