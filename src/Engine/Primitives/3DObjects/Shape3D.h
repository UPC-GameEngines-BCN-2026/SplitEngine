#pragma once
#include <memory>
#include <string>
#include <vector>
#include "GameObject/GameObject.h"
#include "Components/MeshRenderer.h"

namespace Engine
{
	enum class ShapeType {
		Cube,
		Sphere,
		Capsule,
		Cilynder,
		Cone,
		Null
	};

	class Shape3D
	{
	public:
		static std::shared_ptr<GameObject> Create(ShapeType type, std::shared_ptr<GameObject> parent = nullptr);
	};
}