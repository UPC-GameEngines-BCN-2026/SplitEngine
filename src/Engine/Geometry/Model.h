#pragma once
#include <Engine/Components/SubComponents/Texture.h>
#include "ModelNode.h"
#include "Mesh.h"
#include <Engine/Components/Material.h>

// Is a "template", recieves every part of the object
struct Model
{
	std::string path;
	std::vector<std::shared_ptr<Mesh>> meshes;
	std::vector<std::shared_ptr<Material>> materials;
	ModelNode node;
};