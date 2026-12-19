#pragma once
#include "GameObject/GameObject.h"
#include "Components/MeshRenderer.h"
#include <string>

namespace Engine
{
	class Shape2D : public GameObject
	{
	public:
		static std::shared_ptr<GameObject> Create(const std::string& fileName = "Square", std::shared_ptr<GameObject> parent = nullptr);
	};
}