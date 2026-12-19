#include "AudioMeta.h"
#include <imgui.h>
#include "Audio/AudioClip.h"
#include "Resources/ResourceManager.h"

namespace Engine
{
	void AudioMeta::RebuildPreview()
	{
		m_previewKey = { m_forceMono, m_targetSampleRate, m_gainDb, m_normalize, m_normalizeTargetDb, m_trimSilence, m_trimThresholdDb };
		m_previewValid = true;
		m_previewFailed = false;

		AudioClip clip(fs::path(m_assetPath).stem().string(), m_assetPath);
		if (!clip.LoadFromFile(m_assetPath, *this))
		{
			m_previewFailed = true;
			m_previewMin.clear(); m_previewMax.clear();
			return;
		}

		clip.GetWaveform(512, m_previewMin, m_previewMax);
		m_previewDuration = clip.GetDuration();
		m_previewChannels = clip.GetChannels();
		m_previewRate = clip.GetSampleRate();
	}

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

		const auto key = std::make_tuple(m_forceMono, m_targetSampleRate, m_gainDb, m_normalize, m_normalizeTargetDb, m_trimSilence, m_trimThresholdDb);
		if ((!m_previewValid || key != m_previewKey) && !ImGui::IsAnyItemActive()) RebuildPreview();

		ImGui::Separator();
		ImGui::Text("Preview");

		if (m_previewFailed) ImGui::TextDisabled("Could not decode audio");
		else if (m_previewValid && !m_previewMin.empty())
		{
			ImGui::TextDisabled("%.2f s | %u ch | %u Hz", m_previewDuration, m_previewChannels, m_previewRate);

			const ImVec2 size(ImGui::GetContentRegionAvail().x, 90.f);
			const ImVec2 p0 = ImGui::GetCursorScreenPos();
			const ImVec2 p1(p0.x + size.x, p0.y + size.y);
			ImGui::Dummy(size);

			ImDrawList* dl = ImGui::GetWindowDrawList();
			dl->AddRectFilled(p0, p1, IM_COL32(25, 25, 25, 255));

			const float midY = (p0.y + p1.y) * 0.5f;
			const float halfH = size.y * 0.5f - 2.f;
			dl->AddLine(ImVec2(p0.x, midY), ImVec2(p1.x, midY), IM_COL32(80, 80, 80, 255));

			const size_t n = m_previewMin.size();
			for (size_t i = 0; i < n; ++i)
			{
				const float x = p0.x + (float(i) + 0.5f) / float(n) * size.x;
				const float yTop = midY - m_previewMax[i] * halfH;
				const float yBot = midY - m_previewMin[i] * halfH;
				const bool clipped = m_previewMax[i] >= 0.999f || m_previewMin[i] <= -0.999f;
				dl->AddLine(ImVec2(x, yTop), ImVec2(x, std::max(yBot, yTop + 1.f)), clipped ? IM_COL32(230, 70, 70, 255) : IM_COL32(90, 190, 255, 255));
			}
			dl->AddRect(p0, p1, IM_COL32(70, 70, 70, 255));
		}

		if (ImGui::Button("Apply Settings"))
		{
			std::error_code ec;
			Json::Save(FileSystem::GetMetaPath(m_assetPath, ec).string().c_str(), *this);
			AssetMeta meta = *this;
			ResourceManager::Get().RegisterResource(meta);
		}
	}
}