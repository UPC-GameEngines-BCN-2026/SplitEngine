#pragma once

#include "Meta.h"

namespace Engine
{
	class MeshMeta : public Meta
	{
	public:
		MeshMeta() : Meta(ResourceType::MESH) {}
		MeshMeta(UID id) : Meta(id, ResourceType::MESH) {}

		void DrawInspector() override;
	};

	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(MeshMeta, m_type, m_guid, m_assetPath, m_version, m_sourceSize, m_sourceTime);
}