#pragma once

#include <functional>
#include <imgui.h>

class UIWidgets {
public:
	//template <class T>
	void AssetsSelector(std::string& ext, std::function<void(fs::path&)> action);
};