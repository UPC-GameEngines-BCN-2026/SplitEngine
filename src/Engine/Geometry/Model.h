#pragma once
#include <Components/SubComponents/Texture.h>
#include "ModelNode.h"
#include <Components/Mesh.h>
#include <Resources/Resource.h>

namespace Engine
{
	class Material;

	// Is a "template", recieves every part of the object
	class Model : public Resource
	{
	public:
		Model(std::string name, std::string path) : Resource(name, path) {}
		void Release() override;
		void UpdateFrom(const Model& other);

		std::vector<std::shared_ptr<Mesh>> meshes;
		std::vector<std::shared_ptr<Material>> materials;
		ModelNode node;
	};
}