#pragma once
#include <cstdint>
#include <vector>
#include <tuple>
#include "Meta.h"

namespace Engine
{
	class AudioMeta : public Meta
	{
	public:
		AudioMeta() : Meta(ResourceType::AUDIO) {}
		AudioMeta(UID id) : Meta(id, ResourceType::AUDIO) {}

		void DrawInspector() override;

		bool  m_forceMono = false;
		uint32_t m_targetSampleRate = 0;
		float m_gainDb = 0.f;
		bool  m_normalize = false;
		float m_normalizeTargetDb = -1.f;
		bool  m_trimSilence = false;
		float m_trimThresholdDb = -60.f;

		std::vector<float> m_previewMin, m_previewMax;
		float    m_previewDuration = 0.f;
		uint32_t m_previewChannels = 0, m_previewRate = 0;
		bool     m_previewValid = false, m_previewFailed = false;
		std::tuple<bool, uint32_t, float, bool, float, bool, float> m_previewKey;

		void RebuildPreview();
	};

	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(AudioMeta, m_type, m_guid, m_assetPath, m_version, m_sourceSize, m_sourceTime, m_forceMono, m_targetSampleRate, m_gainDb, m_normalize, m_normalizeTargetDb, m_trimSilence, m_trimThresholdDb);
}