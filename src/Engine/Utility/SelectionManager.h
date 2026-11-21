#pragma once

#include <algorithm>
#include <string>
#include <unordered_map>
#include <memory>
#include <vector>

#include "GameObject/GameObject.h"
#include "IAsset.h"
#include <PrintLog/Log.h>

enum class SelectionType
{
	None,
	GameObject,
	Asset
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
		if (lockInspector) return;

		ClearAssetSelection();
		if (std::find(selection.begin(), selection.end(), go) == selection.end())
			selection.push_back(go);
		type = SelectionType::GameObject;

		/*for (int i = 0; i < objectIDs.size(); ++i) {
			if (objectIDs[i].id == go->GetId()) objectIDs[i].selected = true;
		}*/
	}

	// Selects assets
	void SelectAsset(std::shared_ptr<IAsset> asset)
	{
		if (lockInspector) return;

		ClearSelection();

		assetSelection = asset;
		type = SelectionType::Asset;
	}

	void Deselect(std::shared_ptr<GameObject> go)
	{
		auto it = std::find(selection.begin(), selection.end(), go);
		if (it != selection.end()) selection.erase(it);
	}

	void DeselectAsset(std::shared_ptr<GameObject> go)
	{
		auto it = std::find(selection.begin(), selection.end(), go);
		if (it != selection.end()) selection.erase(it);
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

	// Clear all selections (gameobjects & assets)
	void ClearSelection()
	{
		if (lockInspector) return;

		for (int i = 0; i < selection.size(); ++i)
			selection[i]->SetSelected(false);

		selection.clear();
		ClearAssetSelection();
		type = SelectionType::None;
	}

	// Clear only assets
	void ClearAssetSelection()
	{
		assetSelection.reset();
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

	const SelectionType GetSelectionType() const { return type; }

	bool GetLockInspector() const { return lockInspector; }
	void ToogleLockInspector() { lockInspector = !lockInspector; }

private:
	SelectionType type = SelectionType::None;
	std::vector<std::shared_ptr<GameObject>> selection;

	std::shared_ptr<IAsset> assetSelection;

	bool lockInspector = false;

public:
	std::vector<std::pair<uint64_t, std::shared_ptr<GameObject>>> parentObjects; //vector of the objects that are at the root (to use in hierarchy)
};