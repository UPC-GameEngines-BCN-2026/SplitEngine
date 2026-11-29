#include "MeshRenderer.h"
#include <algorithm>
#include <imgui.h>
#include "GameObject/GameObject.h"
#include "Component/ComponentRegistry.h"
#include <PrintLog/Log.h>
#include <Geometry/ModelImporter.h>
#include "MaterialComponent.h"
#include <Scene/SceneManager.h>
#include <Utility/MetaFiles/Meta.h>
#include <Modules/RenderModule.h>

REGISTER_COMPONENT(MeshRenderer);

MeshRenderer::MeshRenderer()
{
	typeId = GetTypeId<MeshRenderer>();
}

void MeshRenderer::DrawInspectorFields()
{
	AssetSelector::AssetAction onSelectModel = [this](fs::path p) { AddModel(p); };
	AssetSelector::AssetAction onDeselectModel = [this](fs::path) { DeleteModel(); };

	modelSelector.Show("Model", { ".model" }, onSelectModel, onDeselectModel, fs::path(modelPath), false);

	ImGui::Checkbox("Draw normals from vertices", &drawNormalsVertices);
	ImGui::Checkbox("Draw normals from triangles", &drawNormalsTriangles);
	ImGui::Checkbox("Draw AABB", &drawAABB);
}

bool MeshRenderer::Init()
{
	auto go = gameObject.lock();
	if (!go) return false;

	if (importedRootId != 0 && !importedRoot)
		importedRoot = SceneManager::GetActiveScene()->FindGameObjectById(importedRootId);

	if (meshes.empty())
		for (auto& [id, mesh] : go->GetComponents<Mesh>()) meshes.push_back(mesh);

	if (materials.empty())
	{
		for (auto& [id, mc] : go->GetComponents<MaterialComponent>())
		{
			if (mc->slot < 0) continue;
			if (mc->slot >= (int)materials.size()) materials.resize(mc->slot + 1);
			materials[mc->slot] = mc->asset;
		}
	}
	return true;
}

void MeshRenderer::Render(const Matrix4x4& view, const Matrix4x4& projection, const std::shared_ptr<Frustum>)
{
	RenderModule::Get().DrawMeshRenderer(*this, view, projection);
}

void MeshRenderer::Destroy()
{
	primitive.reset();
	DeleteModel();
}

void MeshRenderer::AddModel(const fs::path& path)
{
	DeleteModel();

	std::error_code ec;
	std::string mPath = path.string();
	if (FileSystem::ToLower(path.extension().string()) == ".fbx")
	{
		fs::path meta = FileSystem::HasValidMetaFile(path, ec) ? FileSystem::GetMetaPath(path, ec) : FileSystem::AddMetaFile(path, ec);
		if (meta.empty()) return;
		mPath = Json::Load<Meta>(meta.string().c_str()).libPath;
	}
	if (mPath.empty()) return;
	mPath = FileSystem::GetAbsolute(mPath, ec).string();

	auto model = ModelImporter::DeserializeModel(mPath);
	auto parent = gameObject.lock();
	if (!model || !parent) return;

	MaterialManager::Get().BindModelMaterials(model, MaterialManager::ModelMaterialsFolder(model->path));

	importedRoot = SceneManager::InstantiateNodeGameObject(model, model->node, parent);
	if (!importedRoot) return;

	importedRoot->Init();
	modelPath = mPath;
}

void MeshRenderer::DeleteModel()
{
	if (importedRoot)
	{
		auto root = std::move(importedRoot);
		auto owner = gameObject.lock();

		if (owner && !owner->IsPendingDestroy() && !owner->IsDestroyed())
			GameObject::Delete(root);
	}

	meshes.clear();
	materials.clear();
	modelPath = "";
}

int MeshRenderer::AddMaterial(const std::shared_ptr<Material>& m)
{
	auto it = std::find(materials.begin(), materials.end(), m);
	if (it != materials.end()) return int(it - materials.begin());

	materials.push_back(m);
	const int slot = int(materials.size()) - 1;
	if (auto go = gameObject.lock()) go->AddComponent<MaterialComponent>(m, slot);
	return slot;
}

void MeshRenderer::ReplaceMaterial(int slot, const std::shared_ptr<Material>& m)
{
	if (slot < 0) return;
	if (slot >= (int)materials.size()) materials.resize(slot + 1);
	materials[slot] = m;

	if (auto go = gameObject.lock())
		for (auto& [id, mc] : go->GetComponents<MaterialComponent>())
			if (mc->slot == slot) mc->asset = m;
}

void MeshRenderer::AssignMaterialToAll(const std::shared_ptr<Material>& m)
{
	if (!m || meshes.empty()) return;

	if (materials.empty()) AddMaterial(m);
	for (int i = 0; i < (int)materials.size(); ++i) ReplaceMaterial(i, m);
	for (auto& mesh : meshes)
		if (mesh && mesh->GetMaterialIndex() < 0) mesh->SetMaterialIndex(0);
}

void MeshRenderer::AssignMaterialToMesh(Mesh& mesh, const std::shared_ptr<Material>& m)
{
	if (!m) return;
	mesh.SetMaterialIndex(AddMaterial(m));
	mesh.materialPath = m->GetPath().string();
}

const Material& MeshRenderer::GetMaterial(const Mesh& mesh) const
{
	static const Material fallback{};
	const int i = mesh.GetMaterialIndex();
	return (i >= 0 && i < (int)materials.size() && materials[i]) ? *materials[i] : fallback;
}

GPUMesh* MeshRenderer::GetPrimitive()
{
	if (!primitive && !verticesList.empty() && !indicesList.empty())
	{
		VertexLayout layout{};
		layout.stride = 6 * sizeof(float);
		layout.attributes = { {0, 3, 0}, {1, 3, 3 * sizeof(float)} };

		const std::vector<uint32_t> idx(indicesList.begin(), indicesList.end());
		primitive = std::make_unique<GPUMesh>(verticesList.data(), verticesList.size() * sizeof(GLfloat),
			idx.data(), (uint32_t)idx.size(), layout);
	}
	return primitive.get();
}

void MeshRenderer::UpdateAABB()
{
	for (const auto& mesh : meshes)
		if (mesh) mesh->UpdateAABB();
}

std::vector<Vector3> MeshRenderer::GetAABBsMinMax() const
{
	std::vector<Vector3> AABBsVec;
	AABBsVec.reserve(meshes.size() * 2);

	for (const auto& mesh : meshes)
	{
		if (!mesh) continue;
		const AABB box = mesh->GetAABB();
		AABBsVec.push_back(box.GetMin());
		AABBsVec.push_back(box.GetMax());
	}
	return AABBsVec;
}