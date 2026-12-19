#include "IndividualMesh.h"

namespace Engine
{
	void IndividualMesh::Release() {
		if (m_mesh) m_mesh->Destroy();
		m_mesh.reset();
	}

	void IndividualMesh::UpdateFrom(const IndividualMesh& other) {
		if (!other.m_mesh) return;
		if (!m_mesh) m_mesh = std::make_shared<Mesh>();
		m_mesh->UpdateFrom(*other.m_mesh);
		m_name = other.m_name;
		m_path = other.m_path;
	}
}