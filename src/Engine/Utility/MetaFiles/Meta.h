#pragma once

#include <string>
#include <Utility/Json.h>
#include <random>
#include <imgui.h>
#include "Resources/Resource.h"

namespace Engine
{
	class Meta
	{
	public:
		Meta() : m_type(UNKNOWN) { m_guid = 0; }
		Meta(ResourceType type) : m_type(type) { m_guid = ID::GetID(); }
		Meta(UID id, ResourceType type) : m_guid(id), m_type(type) {}

		virtual void DrawInspector() {}

		ResourceType m_type = UNKNOWN;
		UID m_guid = 0;
		std::string m_assetPath = "";
		int m_version = 1;
		uint64_t m_sourceSize = 0;   // Size of the fbx to import
		int64_t  m_sourceTime = 0;   // Date of the fbx to import
	};

	inline std::string GenerateGuid()
	{
		static std::random_device rd;
		uint64_t v = (uint64_t(rd()) << 32) | rd();
		char buf[17];
		std::snprintf(buf, sizeof(buf), "%016llx", (unsigned long long)v);
		return buf;
	}

	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Meta, m_type, m_guid, m_assetPath, m_version, m_sourceSize, m_sourceTime);
}