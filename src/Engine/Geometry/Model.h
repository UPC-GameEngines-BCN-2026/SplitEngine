#pragma once
#include <Components/SubComponents/Texture.h>
#include "ModelNode.h"
#include <Components/Mesh.h>

class Material;

// Is a "template", recieves every part of the object
struct Model
{
	std::string name;
	std::string path;
	std::vector<std::shared_ptr<Mesh>> meshes;
	std::vector<std::shared_ptr<Material>> materials;
	ModelNode node;
};