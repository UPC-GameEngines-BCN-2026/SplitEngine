#include "MeshRenderer.h"
#include <algorithm>
#include <imgui.h>
#include "GameObject/GameObject.h"
#include "Component/ComponentRegistry.h"
#include <PrintLog/Log.h>
#include <Geometry/ModelImporter.h>
#include <Resources/ResourceManager.h>
#include "MaterialComponent.h"
#include <Scene/SceneManager.h>
#include <Utility/MetaFiles/AssetMeta.h>
#include <array>
#include <Modules/RenderModule.h>
#include <Geometry/IndividualMesh.h>

namespace Engine
{
	REGISTER_COMPONENT(MeshRenderer);

	MeshRenderer::MeshRenderer()
	{
		typeId = GetTypeId<MeshRenderer>();
	}

	void MeshRenderer::DrawInspectorFields()
	{
		AssetSelector::AssetAction onSelectModel = [this](fs::path p) { 
			if (p.extension() == ".fbx") AddModel(p);
			else if (p.extension() == ".mesh") AddMesh(p);
		};
		AssetSelector::AssetAction onDeselectModel = [this](fs::path p) { DeleteModel(p); };

		modelSelector.Show("Mesh/Model", { ".fbx", ".mesh" }, onSelectModel, onDeselectModel, modelPath, true);

		ImGui::Checkbox("Draw normals from vertices", &drawNormalsVertices);
		ImGui::Checkbox("Draw normals from triangles", &drawNormalsTriangles);
		ImGui::Checkbox("Draw AABB", &drawAABB);
	}

	bool MeshRenderer::Init()
	{
		auto go = gameObject.lock();
		if (!go) return false;

		if (!importedRootIds.empty() && importedRoots.empty())
			for (uint64_t id : importedRootIds)
				if (auto root = SceneManager::GetActiveScene()->FindGameObjectById(id)) 
					importedRoots.push_back(root);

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

	void MeshRenderer::AddMesh(const fs::path& path) {
		if (path.empty()) return;
		DeleteModel();

		std::error_code ec;
		UID id = 0;
		id = Json::Load<Meta>(path.string().c_str()).m_guid;
		if (id == 0) return;

		auto meshRes = ResourceManager::Get().RequestResource<IndividualMesh>(id);
		auto parent = GetGameObject();
		if (!meshRes || !meshRes->m_mesh || !parent) return;
		auto mesh = meshRes->m_mesh->Clone();
		if (!mesh) return;

		parent->AddComponent(mesh);
		meshes.push_back(mesh);
		mesh->SetGameObject(parent);
		mesh->Init();

		modelPath = path;

		if (auto scene = SceneManager::GetActiveScene()) scene->MarkOctreeDirty();
	}

	void MeshRenderer::AddModel(const fs::path& path)
	{
		DeleteModel();

		std::error_code ec;
		UID id = 0;
		fs::path meta = FileSystem::HasValidMetaFile(path, ec) ? FileSystem::GetMetaPath(path, ec) : FileSystem::AddMetaFile(path, ec);
		if (meta.empty()) return;
		id = Json::Load<Meta>(meta.string().c_str()).m_guid;
		if (id == 0) return;

		auto model = ResourceManager::Get().RequestResource<Model>(id);
		auto parent = GetGameObject();
		if (!model || !parent) return;

		MaterialManager::Get().BindModelMaterials(model, MaterialManager::ModelMaterialsFolder(model->GetPath()));

		// Jumps empty nodes
		const ModelNode* node = &model->node;
		Matrix4x4 skipped = node->transform;
		while (node->meshIndices.empty() && node->children.size() == 1)
		{
			node = &node->children[0];
			skipped = skipped * node->transform;
		}

		// For primitives puts everything in the parent, no need to create a new GameObject
		if (!node->meshIndices.empty())
		{
			SceneManager::AttachNodeMeshes(model, *node, parent, *this);
			for (auto& mesh : meshes) if (mesh) mesh->Init();
		}

		for (const ModelNode& child : node->children)
		{
			ModelNode c = child;
			c.transform = skipped * child.transform;

			auto go = SceneManager::InstantiateNodeGameObject(model, c, parent);
			if (!go) continue;
			go->Init();
			importedRoots.push_back(go);
		}

		modelPath = path;

		if (auto scene = SceneManager::GetActiveScene()) scene->MarkOctreeDirty();
	}

	void MeshRenderer::DeleteModel(const fs::path& path)
	{
		std::error_code ec;
		fs::path assetPath = path.empty() ? modelPath : path;
		if (!assetPath.empty() && FileSystem::HasValidMetaFile(assetPath, ec)) 
			ResourceManager::Get().ReleaseResource(Json::Load<Meta>(FileSystem::GetMetaPath(assetPath, ec).string().c_str()).m_guid);
		auto owner = gameObject.lock();
		const bool ownerAlive = owner && !owner->IsPendingDestroy() && !owner->IsDestroyed();

		auto roots = std::move(importedRoots);
		importedRoots.clear();
		importedRootIds.clear();
		if (ownerAlive) 
			for (auto& r : roots) 
				GameObject::Delete(r);

		if (ownerAlive && !meshes.empty())
		{
			std::unordered_set<uint64_t> ids;
			for (auto& mesh : meshes) if (mesh) ids.insert(mesh->GetId());
			for (auto& [id, m] : owner->GetComponents<MaterialComponent>()) ids.insert(id);
			owner->DeleteComponents(ids);
		}

		meshes.clear();
		materials.clear();
		modelPath = "";

		if (auto scene = SceneManager::GetActiveScene()) scene->MarkOctreeDirty();
	}

	std::vector<uint64_t> MeshRenderer::GetImportedRootIds() const
	{
		if (importedRoots.empty()) return importedRootIds;
		std::vector<uint64_t> ids;
		for (const auto& r : importedRoots)
			if (r) ids.push_back(r->GetId());
		return ids;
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

	void MeshRenderer::DrawGeometry()
	{
		if (IsModel()) { for (const auto& m : meshes) if (m) m->Draw(); }
		else if (GPUMesh* p = GetPrimitive()) p->Draw();
	}

	void MeshRenderer::UpdateAABB()
	{
		for (const auto& mesh : meshes)
			if (mesh) mesh->UpdateAABB();
	}

	Bounds MeshRenderer::GetWorldBounds() const
	{
		Bounds b;
		for (const auto& mesh : meshes)
		{
			if (!mesh) continue;
			const AABB box = mesh->GetAABB();
			if (box.GetVertices().size() != 8) continue;
			b.Encapsulate(box.GetMin());
			b.Encapsulate(box.GetMax());
		}
		if (b.valid || verticesList.empty()) return b;

		auto go = GetGameObject();
		if (!go) return b;

		const Matrix4x4 world = go->transform->GetWorldMatrix();
		for (size_t i = 0; i + 2 < verticesList.size(); i += 6)
			b.Encapsulate(world.MultiplyPoint(Vector3(verticesList[i], verticesList[i + 1], verticesList[i + 2])));
		return b;
	}
}