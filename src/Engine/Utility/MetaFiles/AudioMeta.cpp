#include "AudioMeta.h"
#include <imgui.h>
#include "Resources/ResourceManager.h"

namespace Engine
{
	void AudioMeta::DrawInspector()
	{
		if (m_guid == 0) return;

		ImGui::Text("Audio Settings: %s", fs::path(m_assetPath).stem().string().c_str());
		ImGui::Text("References: %d", ResourceManager::Get().GetRefernceCount(m_guid));

		ImGui::Checkbox("Force Mono", &m_forceMono);

		static const uint32_t rates[] = { 0, 22050, 44100, 48000 };
		static const char* rateNames[] = { "Original", "22050 Hz", "44100 Hz", "48000 Hz" };
		int idx = 0;
		for (int i = 0; i < 4; ++i) if (rates[i] == m_targetSampleRate) idx = i;
		if (ImGui::Combo("Sample Rate", &idx, rateNames, 4)) m_targetSampleRate = rates[idx];

		ImGui::Checkbox("Normalize", &m_normalize);
		if (m_normalize) ImGui::DragFloat("Target Peak (dB)", &m_normalizeTargetDb, 0.1f, -24.f, 0.f);
		ImGui::DragFloat("Gain (dB)", &m_gainDb, 0.1f, -40.f, 20.f);

		ImGui::Checkbox("Trim Silence", &m_trimSilence);
		if (m_trimSilence) ImGui::DragFloat("Threshold (dB)", &m_trimThresholdDb, 0.5f, -96.f, -10.f);

		if (ImGui::Button("Apply Settings"))
		{
			std::error_code ec;
			Json::Save(FileSystem::GetMetaPath(m_assetPath, ec).string().c_str(), *this);
			AssetMeta meta = *this;
			ResourceManager::Get().RegisterResource(meta);
		}
	}
}