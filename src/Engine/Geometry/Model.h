#pragma once
#include <Components/SubComponents/Texture.h>
#include "ModelNode.h"
#include <Components/Mesh.h>
#include <Resources/Resource.h>

class Material;

// Is a "template", recieves every part of the object
class Model : public Resource
{
public:
	Model() : Resource() {}
	void Release() override;
	void DrawInspector() override;

	std::string name;
	std::string path;
	std::vector<std::shared_ptr<Mesh>> meshes;
	std::vector<std::shared_ptr<Material>> materials;
	ModelNode node;
};