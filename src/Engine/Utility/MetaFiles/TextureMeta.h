#pragma once

#include "Meta.h"

namespace Engine
{
	enum class TextureFilter
	{
		Linear,
		Nearest
	};

	enum class TextureWrap
	{
		Clamp,
		Repeat
	};

	class TextureMeta : public Meta
	{
	public:
		TextureMeta() : Meta(ResourceType::TEXTURE) {}
		TextureMeta(UID id) : Meta(id, ResourceType::TEXTURE) {}

		void DrawInspector() override;

		TextureFilter Filter = TextureFilter::Linear;
		TextureWrap Wrap = TextureWrap::Repeat;

		bool generateMipmaps = true;
		bool flipVertical = false;
		bool flipHorizontal = false;

	};

	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(TextureMeta, m_type, m_guid, m_assetPath, m_version, m_sourceSize, m_sourceTime, Filter, Wrap, generateMipmaps, flipVertical, flipHorizontal);
}