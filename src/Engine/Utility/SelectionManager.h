#pragma once

#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "GameObject/GameObject.h"
#include "IAsset.h"
#include <PrintLog/Log.h>
#include <Geometry/ModelImporter.h>
#include <Utility/FileSystem.h>
#include <Utility/Json.h>
#include <Utility/MetaFiles/Meta.h>
#include <Components/MeshRenderer.h>
#include <Components/MaterialComponent.h>
#include <Scene/SceneManager.h>
#include "Utility/AABB.h"

namespace Engine
{
	enum class SelectionType
	{
		None,
		GameObject,
		Asset,
		Resource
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
			if (!go) return;

			bool changed = type != SelectionType::GameObject;

			ClearAssetSelection();
			ClearResourceSelection();

			if (std::find(selection.begin(), selection.end(), go) == selection.end())
			{
				selection.push_back(go);
				go->SetSelected(true);
				changed = true;
			}
			type = SelectionType::GameObject;

			if (changed) ++version;
		}

		// Selects assets
		void SelectAsset(std::shared_ptr<IAsset> asset)
		{
			ClearSelection();
			assetSelection = asset;
			type = asset ? SelectionType::Asset : SelectionType::None;
			++version;
		}

		// Selects resources
		void SelectResource(Meta* resource)
		{
			if (resource == resourceSelection) return;

			ClearSelection();
			resourceSelection = resource;
			type = resource ? SelectionType::Resource : SelectionType::None;
			++version;
		}

		void Deselect(std::shared_ptr<GameObject> go)
		{
			auto it = std::find(selection.begin(), selection.end(), go);
			if (it == selection.end()) return;

			(*it)->SetSelected(false);
			selection.erase(it);
			++version;

			if (selection.empty() && type == SelectionType::GameObject) type = SelectionType::None;
		}

		// Clear all selections (gameobjects, assets, resources)
		void ClearSelection()
		{
			if (type != SelectionType::None || !selection.empty()) ++version;

			for (auto& go : selection)
				if (go) go->SetSelected(false);

			selection.clear();
			ClearAssetSelection();
			ClearResourceSelection();
			type = SelectionType::None;
		}

		// Clear only assets
		void ClearAssetSelection()
		{
			if (!assetSelection) return;
			assetSelection.reset();
			++version;
		}

		// Clear only resources
		void ClearResourceSelection()
		{
			if (!resourceSelection) return;
			delete resourceSelection;
			resourceSelection = nullptr;
			++version;
		}

		void DeleteGameObject(uint64_t id)
		{
			GameObject::Delete(GameObject::FindById(id));
			ClearSelection();
		}

		void RemoveGameObject(uint64_t id)
		{
			auto selected = std::find_if(selection.begin(), selection.end(), [id](const std::shared_ptr<GameObject>& go) { return go->GetId() == id; });
			if (selected != selection.end())
			{
				selection.erase(selected); 
				++version;
			}
			if (selection.empty() && type == SelectionType::GameObject) type = SelectionType::None;

			auto root = std::find_if(parentObjects.begin(), parentObjects.end(), [id](const auto& p) { return p.first == id; });
			if (root != parentObjects.end()) parentObjects.erase(root);
		}

		int GetPosition(uint64_t id) const
		{
			for (int i = 0; i < (int)parentObjects.size(); i++)
				if (parentObjects[i].first == id) return i;

			return -1;
		}

		uint64_t GetVersion() const { return version; }

		const std::vector<std::shared_ptr<GameObject>>& GetSelection() const { return selection; }
		const std::shared_ptr<IAsset>& GetAssetSelection() const { return assetSelection; }
		Meta* GetResourceSelection() const { return resourceSelection; }

		SelectionType GetSelectionType() const { return type; }
		bool HasSelection() const { return type != SelectionType::None; }

		bool GetLockInspector() const { return lockInspector; }
		void ToogleLockInspector() { lockInspector = !lockInspector; }

		Bounds GetBoundingBox()
		{
			bool hasBox = false;
			Vector3 min, max;
			Bounds minMax;
			if (auto* mr = selection[0]->TryGetComponent<MeshRenderer>()) {
				minMax = mr->GetWorldBounds();
				min.x = minMax.min.x;
				min.y = minMax.min.y;
				min.z = minMax.min.z;
				max.x = minMax.max.x;
				max.y = minMax.max.y;
				max.z = minMax.max.z;
				hasBox = true;
			}
			for (auto go : selection) {
				if (auto* mr = go->TryGetComponent<MeshRenderer>()) {
					minMax = mr->GetWorldBounds();
					if (minMax.min.x < min.x) min.x = minMax.min.x;
					if (minMax.min.y < min.y) min.y = minMax.min.y;
					if (minMax.min.z < min.z) min.z = minMax.min.z;
					if (minMax.max.x > max.x) max.x = minMax.max.x;
					if (minMax.max.y > max.y) max.y = minMax.max.y;
					if (minMax.max.z > max.z) max.z = minMax.max.z;
					hasBox = true;
				}
			}
			if (hasBox) {
				minMax.min = min;
				minMax.max = max;
			}
			return minMax;
		}

		// === CHANGE THIS TO ANOTHER CLASS ===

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
			std::shared_ptr<GameObject> gameObject = object ? object : CreateGameObject(path.stem().string());

			std::shared_ptr<MeshRenderer> renderer = gameObject->GetComponent<MeshRenderer>();
			if (!renderer) renderer = gameObject->AddComponent<MeshRenderer>();
			if (renderer) renderer->AddModel(path);

			Select(gameObject);

			return gameObject;
		}

		std::shared_ptr<GameObject> AddMaterial(fs::path path, std::shared_ptr<GameObject> object = nullptr, std::shared_ptr<Material> material = nullptr)
		{
			if (!material) material = MaterialManager::Get().LoadMaterialFromPath(path);
			if (!material) return object;

			material->SetAssetPath(path);

			std::shared_ptr<GameObject> gameObject = object ? object : CreateGameObject(path.stem().string());

			ApplyMaterial(gameObject, material);
			Select(gameObject);

			return gameObject;
		}
		// === ===

	private:
		void ApplyMaterial(const std::shared_ptr<GameObject>& go, const std::shared_ptr<Material>& material)
		{
			if (auto* renderer = go->TryGetComponent<MeshRenderer>())
				for (auto& m : renderer->meshes)
					if (m) m->AddMaterial(material);

			for (auto& [id, child] : go->GetChildren())
				ApplyMaterial(child, material);
		}

	private:
		uint64_t version = 0;

		SelectionType type = SelectionType::None;
		std::vector<std::shared_ptr<GameObject>> selection;

		std::shared_ptr<IAsset> assetSelection;
		Meta* resourceSelection = nullptr;

		bool lockInspector = false;

	public:
		std::vector<std::pair<uint64_t, std::shared_ptr<GameObject>>> parentObjects; //vector of the objects that are at the root (to use in hierarchy)
	};
}