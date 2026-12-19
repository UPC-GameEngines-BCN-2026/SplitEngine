#pragma once

#include "Components/Mesh.h"

namespace Engine
{
	// Wrapper class for storing a single mesh as a resource
	class IndividualMesh : public Resource
	{
	public:
		IndividualMesh(std::string name, std::string path) : Resource(name, path) {}
		void Release() override;
		void UpdateFrom(const IndividualMesh& other);
		std::shared_ptr<Mesh> m_mesh;
	};
}