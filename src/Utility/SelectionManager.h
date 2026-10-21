#pragma once

#include <unordered_map>
#include <memory>

#include "GameObject/GameObject.h"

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

	void Select(std::shared_ptr<GameObject> go)
	{
		if (lockInspector) return;

		if (std::find(selection.begin(), selection.end(), go) == selection.end()) selection.push_back(go);
		/*for (int i = 0; i < objectIDs.size(); ++i) {
			if (objectIDs[i].id == go->GetId()) objectIDs[i].selected = true;
		}*/
	}

	void Deselect(std::shared_ptr<GameObject> go)
	{
		auto it = std::find(selection.begin(), selection.end(), go);
		if (it != selection.end()) selection.erase(it);
	}

	void DeleteGameObject(uint64_t id)
	{
		for (size_t i = 0; i < parentObjects.size(); i++) {
			if (parentObjects[i].first == id)
				parentObjects.erase(parentObjects.begin() + i);
		}
	}

	void ClearSelection()
	{
		if (lockInspector) return;

		selection.clear();
		/*for (int i = 0; i < objectIDs.size();++i) 
		{
			objectIDs[i].selected = false;
		}*/
	}

	int GetPosition(uint64_t id) {
		for (int i = 0; i < parentObjects.size(); i++) {
			if (parentObjects[i].first == id) {
				return i;
			}
		}
	}

	const std::vector<std::shared_ptr<GameObject>>& GetSelection() const
	{
		return selection;
	}

	bool GetLockInspector() const { return lockInspector; }
	void ToogleLockInspector() { lockInspector = !lockInspector; }

private:
	std::vector<std::shared_ptr<GameObject>> selection;
	bool lockInspector = false;

public:
	std::vector<std::pair<uint64_t, std::shared_ptr<GameObject>>> parentObjects; //vector with struct id and name and selection bool of game objects (to use in hierarchy)
};