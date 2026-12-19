#include "ShaderMeta.h"
#include "Resources/ResourceManager.h"
#include "Utility/ShaderUtils.h"

namespace Engine
{
	const std::string ShaderMeta::SHADER_TEXT = "#version 460 core\n\nvoid main()\n{\n\t\n}\n";

	void ShaderMeta::DrawInspector() {
		if (m_guid == 0) return;

		ImGui::Text("Shader Settings: %s", fs::path(m_assetPath).stem().string().c_str());
		ImGui::Text("References: %d", ResourceManager::Get().GetRefernceCount(m_guid));

		if (ImGui::Button("Edit vertex file")) FileSystem::Open(m_vertFile, false);
		if (ImGui::Button("Edit fragment file")) FileSystem::Open(m_fragFile, false);
		if (m_geomFile.empty()) {
			if (ImGui::Button("Create geometry file")) {
				std::error_code ec;
				m_geomFile = fs::path(m_assetPath).replace_extension(".geom").string();
				FileSystem::NewFile(m_geomFile, SHADER_TEXT);
				Json::Save(FileSystem::GetMetaPath(m_assetPath, ec).string().c_str(), *this);
			}
		}
		else if (ImGui::Button("Edit geometry file")) FileSystem::Open(m_geomFile, false);

		if (ImGui::Button("Apply Changes"))
		{
			GLuint p = m_geomFile.empty() ? LoadShaderProgram(m_vertFile, m_fragFile) : LoadShaderProgram(m_vertFile, m_fragFile, m_geomFile);
			if (p == 0) m_error = "NOT SAVED: Could not compile the shader program, check the code.";
			else {
				std::error_code ec;
				Json::Save(FileSystem::GetMetaPath(m_assetPath, ec).string().c_str(), *this);
				AssetMeta meta = *this;
				ResourceManager::Get().RegisterResource(meta);
			}
		}
	}

	std::string ShaderMeta::SaveLib() {
		std::error_code ec;
		fs::path directory = FileSystem::LibraryPath(ec) / std::to_string(m_guid);
		fs::remove_all(directory, ec);
		FileSystem::CrateDirIfNotExists(directory, ec);
		if (ec) return "";

		if (!m_vertFile.empty() && !FileSystem::Exists(m_vertFile, ec)) m_vertFile = "";
		if (!m_fragFile.empty() && !FileSystem::Exists(m_fragFile, ec)) m_fragFile = "";
		if (!m_geomFile.empty() && !FileSystem::Exists(m_geomFile, ec)) m_geomFile = "";

		fs::path libPath = directory / fs::path(m_assetPath).filename().replace_extension(".shader");
		Json::Save(libPath.string().c_str(), *this);
		return libPath.string();
	}
}