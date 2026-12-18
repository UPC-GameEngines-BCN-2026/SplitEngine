#include "Mesh.h"
#include <PrintLog/Log.h>
#include <imgui.h>
#include <Component/ComponentRegistry.h>
/*Engine should not include Editor classes*/ #include "../Editor/Widgets/AssetSelector.h"
#include <Geometry/ModelImporter.h>
#include <GameObject/GameObject.h>
#include <Components/MeshRenderer.h>
#include <Modules/MaterialManager.h>

namespace Engine
{
	REGISTER_COMPONENT(Mesh);

	void Mesh::DrawInspectorFields()
	{
		ImGui::SeparatorText("Mesh");

		ImGui::Text("Mesh name: %s", meshName.c_str());
		ImGui::Text("Number of vertices: %d", (int)vertices.size());
		ImGui::Text("Number of indices: %d", (int)indices.size());
		ImGui::Text("Number of faces: %d", numberOfFaces);

		ImGui::SeparatorText("Material");

		fs::path current;
		if (auto go = gameObject.lock())
		{
			if (auto* r = go->TryGetComponent<MeshRenderer>())
			{
				const int i = GetMaterialIndex();
				if (i >= 0 && i < (int)r->materials.size() && r->materials[i]) current = r->materials[i]->GetPath();
			}
		}

		AssetSelector::AssetAction onSelectMat = [this](fs::path p) { AddMaterial(p); };
		AssetSelector::AssetAction onDeselectMat = [this](fs::path) { DeleteMaterial(); };

		materialSelector.Show("Material", { ".mat" }, onSelectMat, onDeselectMat, current, false);
	}

	Mesh::Mesh(std::vector<Vertex> vertices, std::vector<uint32_t> indices, int materialIndex, int numberOfFaces, std::string name, VertexLayoutType type)
	{
		SetData(std::move(vertices), std::move(indices), materialIndex, numberOfFaces, std::move(name), type);
	}

	bool Mesh::Init()
	{
		if (vertices.empty())
		{
			if (meshPath.empty() || !LoadFromLibrary())
			{
				LOG_ERROR("Could not load mesh file: ", meshPath);
				return false;
			}
		}

		CreateAABB();
		if (!gpu) Upload();
		else UpdateAABBVBO();
		return true;
	}

	void Mesh::CreateAABB()
	{
		if (vertices.empty())
		{
			aabb.SetVertices({});
			return;
		}

		Matrix4x4 worldMatrix = GetGameObject()->transform->GetWorldMatrix();
		Vector3 v = worldMatrix.MultiplyPoint(vertices[0].position);
		float bbMinX = v.x, bbMinY = v.y, bbMinZ = v.z, bbMaxX = v.x, bbMaxY = v.y, bbMaxZ = v.z;

		for (size_t i = 1; i < vertices.size(); ++i)
		{
			v = worldMatrix.MultiplyPoint(vertices[i].position);

			if (v.x < bbMinX) bbMinX = v.x;
			if (v.x > bbMaxX) bbMaxX = v.x;

			if (v.y < bbMinY) bbMinY = v.y;
			if (v.y > bbMaxY) bbMaxY = v.y;

			if (v.z < bbMinZ) bbMinZ = v.z;
			if (v.z > bbMaxZ) bbMaxZ = v.z;
		}

		std::vector<Vector3> bVertices(8);
		bVertices[0] = Vector3(bbMinX, bbMinY, bbMinZ);
		bVertices[1] = Vector3(bbMaxX, bbMinY, bbMinZ);
		bVertices[2] = Vector3(bbMaxX, bbMaxY, bbMinZ);
		bVertices[3] = Vector3(bbMinX, bbMaxY, bbMinZ);
		bVertices[4] = Vector3(bbMinX, bbMinY, bbMaxZ);
		bVertices[5] = Vector3(bbMaxX, bbMinY, bbMaxZ);
		bVertices[6] = Vector3(bbMaxX, bbMaxY, bbMaxZ);
		bVertices[7] = Vector3(bbMinX, bbMaxY, bbMaxZ);

		aabb.SetVertices(bVertices);
	}

	void Mesh::UpdateAABB()
	{
		CreateAABB();
		UpdateAABBVBO();
	}

	void Mesh::UpdateAABBVBO()
	{
		const std::vector<Vector3> corners = aabb.GetVertices();
		if (corners.size() != 8) return;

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
		else
		{
			aabbGpu->VB().SetSubData(0, corners.data(), sizeof(Vector3) * corners.size());
		}
	}

	void Mesh::Upload()
	{
		gpu = std::make_unique<GPUMesh>(vertices, indices, m_vertexLayout);
		UpdateAABBVBO();
	}

	void Mesh::AddMaterial(fs::path path)
	{
		auto material = MaterialManager::Get().LoadMaterialFromPath(path);
		auto parent = gameObject.lock();
		if (!material || !parent) return;

		if (auto* r = parent->TryGetComponent<MeshRenderer>()) r->AssignMaterialToMesh(*this, material);
	}

	void Mesh::AddMaterial(std::shared_ptr<Material> material)
	{
		auto parent = gameObject.lock();
		if (!material || !parent) return;

		if (auto* r = parent->TryGetComponent<MeshRenderer>()) r->AssignMaterialToMesh(*this, material);
	}

	void Mesh::DeleteMaterial()
	{
		SetMaterialIndex(-1);
		materialPath = "";
	}

	void Mesh::UpdateFrom(const Mesh& other)
	{
		vertices = other.vertices;
		indices = other.indices;

		materialIndex = other.materialIndex;
		numberOfFaces = other.numberOfFaces;
		meshName = other.meshName;
		layoutType = other.layoutType;

		materialPath = other.materialPath;
		meshPath = other.meshPath;

		gpu.reset();
		aabbGpu.reset();

		Upload();
		UpdateAABB();
	}

	bool Mesh::LoadFromLibrary()
	{
		std::error_code ec;
		fs::path library = FileSystem::LibraryPath(ec);
		if (ec || meshPath.empty()) return false;

		ModelImporter::MeshData d;
		if (!ModelImporter::ReadMeshFile((library / meshPath).string(), d)) return false;
		SetData(std::move(d.vertices), std::move(d.indices), materialIndex, d.numberOfFaces, std::move(d.name), d.type);
		return true;
	}

	void Mesh::SetData(std::vector<Vertex> vertices, std::vector<uint32_t> indices, int materialIndex, int numberOfFaces, std::string name, VertexLayoutType type)
	{
		this->vertices = std::move(vertices);
		this->indices = std::move(indices);
		this->materialIndex = materialIndex;
		this->numberOfFaces = numberOfFaces;

		meshName = std::move(name);
		layoutType = type;
		m_vertexLayout = Vertex::MakeLayout(type);
		gpu.reset();
	}
}