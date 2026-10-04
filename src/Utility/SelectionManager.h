#pragma once

#include <unordered_map>
#include <memory>

#include "GameObject/GameObject.h"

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
		if (std::find(selection.begin(), selection.end(), go) == selection.end()) selection.push_back(go);
	}

	void Deselect(std::shared_ptr<GameObject> go)
	{
		auto it = std::find(selection.begin(), selection.end(), go);
		if (it != selection.end()) selection.erase(it);
	}

	void ClearSelection()
	{
		selection.clear();
	}

	const std::vector<std::shared_ptr<GameObject>>& GetSelection() const
	{
		return selection;
	}

private:
	std::vector<std::shared_ptr<GameObject>> selection;
};