#pragma once
#include <Components/SubComponents/Texture.h>
#include "ModelNode.h"
#include "Mesh.h"
#include "Material.h"

// Is a "template", recieves every part of the object
struct Model
{
	const std::string FILE_EXTENSION = ".sem";
	std::string path;
	std::vector<std::shared_ptr<Mesh>> meshes;
	std::vector<std::shared_ptr<Material>> materials;
	ModelNode node;
};