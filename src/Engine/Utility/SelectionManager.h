#pragma once

#include <algorithm>
#include <string>
#include <unordered_map>
#include <memory>
#include <vector>

#include "GameObject/GameObject.h"
#include "IAsset.h"
#include <PrintLog/Log.h>
#include <Geometry/ModelImporter.h>
#include <Utility/MetaFiles/Meta.h>
#include <Components/MeshRenderer.h>
#include <Components/MaterialComponent.h>
#include <Scene/SceneManager.h>
#include "Utility/AABB.h"

enum class SelectionType
{
	None,
	GameObject,
	Asset,
	Resource
};

struct Selected {
	uint64_t id;
	std::string name;
	bool selected = false;
};

class SelectionManager
{
public:
	static SelectionManager& Get()
	{
		static SelectionManager instance;
		return instance;
	}

	// Selects gameObjects
	void Select(std::shared_ptr<GameObject> go)
	{
		//if (lockInspector) return;

		ClearAssetSelection();
		ClearResourceSelection();
		if (std::find(selection.begin(), selection.end(), go) == selection.end()) {
			selection.push_back(go);
			go->SetSelected(true);
		}
		type = SelectionType::GameObject;

		/*for (int i = 0; i < objectIDs.size(); ++i) {
			if (objectIDs[i].id == go->GetId()) objectIDs[i].selected = true;
		}*/
	}

	// Selects assets
	void SelectAsset(std::shared_ptr<IAsset> asset)
	{
		//if (lockInspector) return;

		ClearSelection();

		assetSelection = asset;
		type = SelectionType::Asset;
	}

	// Selects resources
	void SelectResource(Meta* resource)
	{
		//if (lockInspector) return;

		ClearSelection();

		resourceSelection = resource;
		type = SelectionType::Resource;
	}

	void Deselect(std::shared_ptr<GameObject> go)
	{
		auto it = std::find(selection.begin(), selection.end(), go);
		if (it != selection.end()) {
			(*it)->SetSelected(false);
			selection.erase(it);
		}
	}

	void DeleteGameObject(uint64_t id)
	{
		GameObject::Delete(GameObject::FindById(id));
		ClearSelection();
	}

	void RemoveGameObject(uint64_t id)
	{
		auto selected = std::find_if(selection.begin(), selection.end(), [id](const std::shared_ptr<GameObject>& go) { return go->GetId() == id; });
		if (selected != selection.end()) selection.erase(selected);
		if (selection.empty() && type == SelectionType::GameObject) type = SelectionType::None;

		auto root = std::find_if(parentObjects.begin(), parentObjects.end(), [id](const auto& p) { return p.first == id; });
		if (root != parentObjects.end()) parentObjects.erase(root);
	}

	// Clear all selections (gameobjects, assets, resources)
	void ClearSelection()
	{
		//if (lockInspector) return;

		for (int i = 0; i < selection.size(); ++i)
			selection[i]->SetSelected(false);

		selection.clear();
		ClearAssetSelection();
		ClearResourceSelection();
		type = SelectionType::None;
	}

	// Clear only assets
	void ClearAssetSelection()
	{
		assetSelection.reset();
	}

	// Clear only resources
	void ClearResourceSelection()
	{
		delete resourceSelection;
		resourceSelection = nullptr;
	}

	int GetPosition(uint64_t id) {
		for (int i = 0; i < parentObjects.size(); i++) {
			if (parentObjects[i].first == id) {
				return i;
			}
		}
		return -1;
	}

	const std::vector<std::shared_ptr<GameObject>>& GetSelection() const
	{
		return selection;
	}

	const std::shared_ptr<IAsset>& GetAssetSelection() const
	{
		return assetSelection;
	}

	Meta* GetResourceSelection() const
	{
		return resourceSelection;
	}

	const SelectionType GetSelectionType() const { return type; }

	bool GetLockInspector() const { return lockInspector; }
	void ToogleLockInspector() { lockInspector = !lockInspector; }

	std::shared_ptr<GameObject> CreateGameObject(std::string name = "")
	{
		std::shared_ptr<GameObject> emptyGameObject = std::make_shared<GameObject>();
		if (!name.empty()) emptyGameObject->SetName(name);
		emptyGameObject->transform->localPosition = { 0.0f, 0.0f, 0.0f };
		emptyGameObject->transform->localRotation = { 0.0f, 0.0f, 0.0f };
		emptyGameObject->transform->localScale = { 1.0f, 1.0f, 1.0f };
		SceneManager::Get().GetActiveScene()->AddGameObject(emptyGameObject);
		return emptyGameObject;
	}

	std::shared_ptr<GameObject> AddAssetToObject(fs::path path, std::shared_ptr<GameObject> object = nullptr)
	{
		std::error_code ec;
		fs::path metaPath = "";

		if (path.extension() == ".mat") return AddMaterial(path, object);

		if (FileSystem::HasValidMetaFile(path, ec)) metaPath = FileSystem::GetMetaPath(path, ec);
		else metaPath = FileSystem::AddMetaFile(path, ec);
		if (metaPath.empty()) return object;

		Meta metaInfo = Json::Load<Meta>(metaPath.string().c_str());
		if (metaInfo.m_assetPath.empty()) return object;

		switch (metaInfo.m_type)
		{
		case MODEL: return Add3DModel(metaInfo.m_assetPath, object);
		case UNKNOWN:
		default:
			return object;
		}
	}

	std::shared_ptr<GameObject> Add3DModel(fs::path path, std::shared_ptr<GameObject> object = nullptr)
	{
		std::string name = path.stem().string();

		std::shared_ptr<GameObject> gameObject = object ? object : CreateGameObject(name);

		std::shared_ptr<MeshRenderer> renderer;
		renderer = gameObject->GetComponent<MeshRenderer>();
		if (!renderer) renderer = gameObject->AddComponent<MeshRenderer>();
		if (renderer) renderer->AddModel(path);

		Select(gameObject);

		return gameObject;
	}

	std::shared_ptr<GameObject> AddMaterial(fs::path path, std::shared_ptr<GameObject> object = nullptr, std::shared_ptr<Material> material = nullptr)
	{
		/*auto& material = ModelImporter::Get().DeserializeMaterial(path.string());
		if (!material) return;*/

		std::string name = path.stem().string();

		std::shared_ptr<GameObject> gameObject = object ? object : CreateGameObject(name);

		//auto& material = MaterialManager::Get().LoadMaterialFromPath(path);
		if (!material) material = MaterialManager::Get().LoadMaterialFromPath(path);
		if (!material) return gameObject;

		material->SetAssetPath(path);

		auto* renderer = gameObject->TryGetComponent<MeshRenderer>();
		if (renderer) for (auto& m : renderer->meshes) m->AddMaterial(material);
		/*else {
			auto& matComp = gameObject->AddComponent<MaterialComponent>(material);
			matComp->SetAsset(material);
		}*/

		for (auto& [id, go] : gameObject->GetChildren()) AddMaterial(path, go, material);

		/*
		auto* prevMaterial = gameObject->TryGetComponent<Material>();

		if (prevMaterial && prevMaterial->GetId() == material->GetId()) return;

		//if (prevMaterial) gameObject->DeleteComponent(prevMaterial->GetId());
		if (auto& renderer = gameObject->GetComponent<MeshRenderer>()) renderer->materials.push_back(material);

		gameObject->AddComponent<Material>(material);

		auto* renderer = gameObject->TryGetComponent<MeshRenderer>();
		if (renderer) renderer->materials.push_back(material);
		*/
		Select(gameObject);

		return gameObject;
	}

	std::vector<Vector3> GetBoundingBox()
	{
		Vector3 min, max;
		std::vector<Vector3> minMax = selection[0]->TryGetComponent<MeshRenderer>()->GetAABBsMinMax();
		if (minMax.size() == 0) return minMax;
		min.x = minMax[0].x;
		min.y = minMax[0].y;
		min.z = minMax[0].z;
		max.x = minMax[1].x;
		max.y = minMax[1].y;
		max.z = minMax[1].z;
		for (auto go : selection) {
			minMax = go->TryGetComponent<MeshRenderer>()->GetAABBsMinMax();
			if (minMax[0].x < min.x) min.x = minMax[0].x;
			if (minMax[0].y < min.y) min.y = minMax[0].y;
			if (minMax[0].z < min.z) min.z = minMax[0].z;
			if (minMax[1].x > max.x) max.x = minMax[1].x;
			if (minMax[1].y > max.y) max.y = minMax[1].y;
			if (minMax[1].z > max.z) max.z = minMax[1].z;
		}
		minMax[0] = min;
		minMax[1] = max;
		return (minMax);
	}

private:
	SelectionType type = SelectionType::None;
	std::vector<std::shared_ptr<GameObject>> selection;

	std::shared_ptr<IAsset> assetSelection;
	Meta* resourceSelection;

	bool lockInspector = false;

public:
	std::vector<std::pair<uint64_t, std::shared_ptr<GameObject>>> parentObjects; //vector of the objects that are at the root (to use in hierarchy)
};