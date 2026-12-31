#include "MeshRenderer.h"
#include <algorithm>
#include <imgui.h>
#include "GameObject/GameObject.h"
#include "Component/ComponentRegistry.h"
#include <PrintLog/Log.h>
#include <Geometry/Model.h>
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
		ImGui::SeparatorText("Materials");

		ImGui::PushID("RendererMaterial");
		AssetSelector::AssetAction onSelectMat = [this](fs::path p) {
			if (auto m = MaterialManager::Get().LoadMaterialFromPath(p)) SetMaterial(m);
			};
		AssetSelector::AssetAction onDeselectMat = [this](fs::path) { ReplaceMaterial(0, nullptr); };
		const fs::path current = (!materials.empty() && materials[0]) ? materials[0]->GetPath() : fs::path();
		materialSelector.Show("Element 0", { ".mat" }, onSelectMat, onDeselectMat, current, false);
		ImGui::PopID();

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

		if (materials.empty())
		{
			for (auto& [id, mc] : go->GetComponents<MaterialComponent>())
			{
				if (mc->slot < 0) continue;
				if (mc->slot >= (int)materials.size()) materials.resize(mc->slot + 1);
				materials[mc->slot] = mc->asset;
			}
		}

		std::vector<std::shared_ptr<MeshFilter>> filters;
		for (auto& [id, f] : go->GetComponents<MeshFilter>()) filters.push_back(f);
		if (filters.empty())
		{
			if (!importedRootIds.empty()) go->DeleteComponent(GetId());
			return true;
		}
		std::sort(filters.begin(), filters.end(), [](const auto& a, const auto& b) { return a->GetId() < b->GetId(); });

		auto materialAt = [this](int slot) { return slot < (int)materials.size() ? materials[slot] : nullptr; };

		for (size_t i = 1; i < filters.size(); ++i)
		{
			filters[i]->Init();
			if (auto mesh = filters[i]->GetMesh())
			{
				auto child = GameObject::Initialize(mesh->GetName(), go);
				child->AddComponent<MeshRenderer>()->SetMesh(mesh, materialAt(filters[i]->materialSlot));
				importedRoots.push_back(child);
			}
			go->DeleteComponent(filters[i]->GetId());
		}

		filter = filters[0];
		filters[0]->Init();

		if (filters[0]->materialSlot != 0 || materials.size() > 1)
		{
			const auto material = materialAt(filters[0]->materialSlot);
			for (auto& [id, mc] : go->GetComponents<MaterialComponent>())
				if (mc->slot > 0) go->DeleteComponent(id);
			materials.resize(1);
			if (material) SetMaterial(material);
			filters[0]->materialSlot = 0;
		}

		UpdateAABB();
		return true;
	}

	std::shared_ptr<Mesh> MeshRenderer::GetMesh() const
	{
		auto f = filter.lock();
		if (!f)
		{
			auto go = gameObject.lock();
			if (!go) return nullptr;
			f = go->GetComponent<MeshFilter>();
			filter = f;
		}
		return f ? f->GetMesh() : nullptr;
	}

	void MeshRenderer::SetMesh(const std::shared_ptr<Mesh>& mesh, const std::shared_ptr<Material>& material)
	{
		auto go = gameObject.lock();
		if (!go) return;

		auto f = filter.lock();
		if (!f) f = go->GetComponent<MeshFilter>();
		if (!f) f = go->AddComponent<MeshFilter>();
		filter = f;

		f->SetMesh(mesh);
		if (material) SetMaterial(material);
		UpdateAABB();

		if (auto scene = SceneManager::GetActiveScene()) scene->MarkOctreeDirty(go);
	}

	void MeshRenderer::SetMaterial(const std::shared_ptr<Material>& m)
	{
		ReplaceMaterial(0, m);
		if (auto go = gameObject.lock())
		{
			for (auto& [id, mc] : go->GetComponents<MaterialComponent>())
				if (mc->slot == 0) return;
			go->AddComponent<MaterialComponent>(m, 0);
		}
	}

	void MeshRenderer::Render(const Matrix4x4& view, const Matrix4x4& projection, const std::shared_ptr<Frustum>)
	{
		RenderModule::Get().DrawMeshRenderer(*this, view, projection);
	}

	void MeshRenderer::Destroy()
	{
		primitive.reset();
		aabbGpu.reset();

		std::error_code ec;
		if (!modelPath.empty() && FileSystem::HasValidMetaFile(modelPath, ec))
			ResourceManager::Get().ReleaseResource(Json::Load<Meta>(FileSystem::GetMetaPath(modelPath, ec).string().c_str()).m_guid);
	}

	void MeshRenderer::AddMesh(const fs::path& path) {
		if (path.empty()) return;
		DeleteModel();

		UID id = Json::Load<Meta>(path.string().c_str()).m_guid;
		if (id == 0) return;

		auto meshRes = ResourceManager::Get().RequestResource<IndividualMesh>(id);
		if (!meshRes || !meshRes->m_mesh) return;

		SetMesh(meshRes->m_mesh, nullptr);
		modelPath = path;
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

		if (!IsModel())
		{
			modelPath = "";
			importedRoots.clear();
			parent->DeleteComponent(GetId());
		}

		if (auto scene = SceneManager::GetActiveScene()) if (auto go = gameObject.lock()) scene->MarkOctreeDirty(go);
	}

	void MeshRenderer::DeleteModel(const fs::path& path)
	{
		std::error_code ec;
		fs::path assetPath = path.empty() ? modelPath : path;
		if (!assetPath.empty() && FileSystem::HasValidMetaFile(assetPath, ec)) 
			ResourceManager::Get().ReleaseResource(Json::Load<Meta>(FileSystem::GetMetaPath(assetPath, ec).string().c_str()).m_guid);
		auto owner = gameObject.lock();
		const bool ownerAlive = owner && !owner->IsPendingDestroy() && !owner->IsDestroyed();

		importedRoots.clear();
		importedRootIds.clear();

		if (ownerAlive)
		{
			if (auto f = filter.lock()) f->SetMesh(nullptr);
			UpdateAABB();
		}
		modelPath = "";

		if (auto scene = SceneManager::GetActiveScene()) if (auto go = gameObject.lock()) scene->MarkOctreeDirty(go);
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
		if (m && IsModel()) SetMaterial(m);
	}

	void MeshRenderer::AssignMaterialToMesh(Mesh&, const std::shared_ptr<Material>& m)
	{
		if (m) SetMaterial(m);
	}

	const Material& MeshRenderer::GetMaterial() const
	{
		static const Material fallback{};
		return (!materials.empty() && materials[0]) ? *materials[0] : fallback;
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
		if (auto mesh = GetMesh()) mesh->Draw();
		else if (GPUMesh* p = GetPrimitive()) p->Draw();
	}

	void MeshRenderer::CreateAABB()
	{
		auto mesh = GetMesh();
		auto go = GetGameObject();
		if (!mesh || !go || mesh->GetVertices().empty())
		{
			aabb.SetVertices({});
			return;
		}

		const Matrix4x4 world = go->transform->GetWorldMatrix();
		Bounds b;
		for (const Vertex& v : mesh->GetVertices()) b.Encapsulate(world.MultiplyPoint(v.position));

		const Vector3 a = b.min, c = b.max;
		aabb.SetVertices({
			Vector3(a.x, a.y, a.z), Vector3(c.x, a.y, a.z), Vector3(c.x, c.y, a.z), Vector3(a.x, c.y, a.z),
			Vector3(a.x, a.y, c.z), Vector3(c.x, a.y, c.z), Vector3(c.x, c.y, c.z), Vector3(a.x, c.y, c.z) });
	}

	void MeshRenderer::UpdateAABB()
	{
		CreateAABB();
		UpdateAABBVBO();
	}

	void MeshRenderer::UpdateAABBVBO()
	{
		const std::vector<Vector3> corners = aabb.GetVertices();
		if (corners.size() != 8) { aabbGpu.reset(); return; }

		if (!aabbGpu)
		{
			const auto aabbIndices = aabb.GetIndices();
			const std::vector<uint32_t> idx(aabbIndices.begin(), aabbIndices.end());

			VertexLayout layout{};
			layout.stride = sizeof(Vector3);
			layout.attributes = { {0, 3, 0} };

			aabbGpu = std::make_unique<GPUMesh>(corners.data(), sizeof(Vector3) * corners.size(),
				idx.data(), (uint32_t)idx.size(), layout, GL_DYNAMIC_DRAW);
		}
		else aabbGpu->VB().SetSubData(0, corners.data(), sizeof(Vector3) * corners.size());
	}

	Bounds MeshRenderer::GetWorldBounds() const
	{
		Bounds b;
		if (aabb.GetVertices().size() == 8)
		{
			b.Encapsulate(aabb.GetMin());
			b.Encapsulate(aabb.GetMax());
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