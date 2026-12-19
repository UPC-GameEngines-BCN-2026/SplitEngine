#include "Model.h"
#include "Resources/ResourceManager.h"
#include "Components/Material.h"

namespace Engine
{
	void Model::Release() {

	}

	void Model::UpdateFrom(const Model& other) {
		m_id = other.m_id;
		m_name = other.m_name;
		m_path = other.m_path;
		node = other.node;
		for (size_t i = 0; i < std::min(meshes.size(), other.meshes.size()); ++i) meshes[i]->UpdateFrom(*other.meshes[i]);
		for (size_t i = 0; i < std::min(materials.size(), other.materials.size()); ++i) materials[i]->UpdateFrom(*other.materials[i]);
	}
}