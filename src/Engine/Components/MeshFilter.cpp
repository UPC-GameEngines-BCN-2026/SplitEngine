#include "MeshFilter.h"
#include <imgui.h>
#include <Component/ComponentRegistry.h>
#include <Components/MeshRenderer.h>
#include <GameObject/GameObject.h>
#include <Geometry/IndividualMesh.h>
#include <Resources/ResourceManager.h>
#include <Utility/MetaFiles/AssetMeta.h>

namespace Engine
{
	REGISTER_COMPONENT_WITH_NAME(MeshFilter, Mesh);

	void MeshFilter::DrawInspectorFields()
	{
		ImGui::PushID(this);

		AssetSelector::AssetAction onSelect = [this](fs::path p) { SelectMesh(p); };
		AssetSelector::AssetAction onDeselect = [this](fs::path) { ClearMesh(); };

		const fs::path current = mesh ? fs::path(mesh->GetName()) : fs::path();
		meshSelector.Show("Mesh", { ".mesh", ".fbx" }, onSelect, onDeselect, current, true);

		if (mesh && ImGui::TreeNode("Info"))
		{
			ImGui::Text("Vertices: %d", (int)mesh->GetVertices().size());
			ImGui::Text("Indices: %d", (int)mesh->GetIndices().size());
			ImGui::Text("Faces: %d", mesh->GetNumberOfFaces());
			ImGui::TreePop();
		}

		ImGui::PopID();
	}

	bool MeshFilter::Init()
	{
		if (mesh) return mesh->Init();
		if (meshPath.empty()) return true;

		auto loaded = std::make_shared<Mesh>();
		loaded->meshPath = meshPath;
		if (loaded->Init()) mesh = loaded;
		return true;
	}

	void MeshFilter::SetMesh(std::shared_ptr<Mesh> newMesh)
	{
		mesh = std::move(newMesh);
		meshPath = mesh ? mesh->meshPath : "";
		materialSlot = 0;
		if (mesh) mesh->Init();
	}

	void MeshFilter::SelectMesh(const fs::path& path)
	{
		auto go = GetGameObject();
		if (!go) return;
		auto* renderer = go->TryGetComponent<MeshRenderer>();

		if (path.extension() == ".fbx")
		{
			if (renderer) renderer->AddModel(path);
			else go->AddComponent<MeshRenderer>()->AddModel(path);
		}
		else if (path.extension() == ".mesh")
		{
			if (renderer) { renderer->AddMesh(path); return; }

			const UID id = Json::Load<Meta>(path.string().c_str()).m_guid;
			if (id == 0) return;
			auto resource = ResourceManager::Get().RequestResource<IndividualMesh>(id);
			if (resource && resource->m_mesh) SetMesh(resource->m_mesh);
		}
	}

	void MeshFilter::ClearMesh()
	{
		auto go = GetGameObject();
		if (auto* renderer = go ? go->TryGetComponent<MeshRenderer>() : nullptr) renderer->DeleteModel();
		else SetMesh(nullptr);
	}
}