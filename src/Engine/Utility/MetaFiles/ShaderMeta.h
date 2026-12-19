#pragma once
#include <cstdint>
#include "Meta.h"

namespace Engine
{
	class AssetSelector;

	enum ShaderFileType {
		VERT,
		FRAG,
		GEOM
	};

	class ShaderMeta : public Meta
	{
	public:
		ShaderMeta() : Meta(ResourceType::SHADER) {}
		ShaderMeta(UID id) : Meta(id, ResourceType::SHADER) {}

		void DrawInspector() override;


		std::string SaveLib();

		std::string m_vertFile = "";
		std::string m_fragFile = "";
		std::string m_geomFile = "";

		std::string m_error = "";


		const static std::string SHADER_TEXT;
	};

	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(ShaderMeta, m_type, m_guid, m_assetPath, m_version, m_sourceSize, m_sourceTime, m_vertFile, m_fragFile, m_geomFile);
}