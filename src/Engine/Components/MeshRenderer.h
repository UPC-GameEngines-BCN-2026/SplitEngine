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

class MeshRenderer : public Component
{
public:
	MeshRenderer();

	virtual void DrawInspectorFields() override;
	bool Init() override;
	virtual void Render(const Matrix4x4& view, const Matrix4x4& projection, const std::shared_ptr<Frustum> frustum) override;
	virtual void Destroy() override;

	void AddModel(const fs::path& path);
	void DeleteModel();
	uint64_t GetImportedRootId() const { return importedRoot ? importedRoot->GetId() : 0; }

	int  AddMaterial(const std::shared_ptr<Material>& m);
	void ReplaceMaterial(int slot, const std::shared_ptr<Material>& m);
	void AssignMaterialToAll(const std::shared_ptr<Material>& m);
	void AssignMaterialToMesh(Mesh& mesh, const std::shared_ptr<Material>& m);
	const Material& GetMaterial(const Mesh& mesh) const;

	const std::vector<std::shared_ptr<Mesh>>& GetMeshes() const { return meshes; }
	bool IsModel() const { return !meshes.empty(); }

	GPUMesh* GetPrimitive();
	void RebuildPrimitive() { primitive.reset(); }

	void UpdateAABB();
	std::vector<Vector3> GetAABBsMinMax() const;

	bool DrawsVertexNormals()   const { return drawNormalsVertices; }
	bool DrawsTriangleNormals() const { return drawNormalsTriangles; }
	bool DrawsAABB()            const { return drawAABB; }

private:
	std::shared_ptr<GameObject> importedRoot;
	std::unique_ptr<GPUMesh> primitive;

	AssetSelector modelSelector;
	bool drawNormalsVertices = false;
	bool drawNormalsTriangles = false;
	bool drawAABB = false;

public:
	std::string modelPath = "";

	std::vector<std::shared_ptr<Mesh>> meshes;
	std::vector<std::shared_ptr<Material>> materials;

	std::vector<GLfloat> verticesList;
	std::vector<GLint> indicesList;

	uint64_t importedRootId = 0;
};

inline void to_json(json& j, const MeshRenderer& r)
{
	std::error_code ec;
	fs::path library = FileSystem::LibraryPath(ec);
	j["modelPath"] = r.modelPath.empty() ? "" : FileSystem::Relative(r.modelPath, ec, library).string();
	j["importedRoot"] = r.GetImportedRootId();
}

inline void from_json(const json& j, MeshRenderer& r)
{
	std::error_code ec;
	fs::path library = FileSystem::LibraryPath(ec);
	std::string relative = j.value("modelPath", "");
	r.modelPath = relative.empty() ? "" : (library / relative).string();
	r.importedRootId = j.value("importedRoot", 0ull);
}