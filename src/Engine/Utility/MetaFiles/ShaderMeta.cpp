#include "ShaderMeta.h"
#include "Resources/ResourceManager.h"
#include "Utility/ShaderUtils.h"

void ShaderMeta::DrawInspector() {
	if (m_guid == 0) return;

	ImGui::Text("Shader Settings: %s", fs::path(m_assetPath).stem().string().c_str());
	ImGui::Text("References: %d", ResourceManager::Get().GetRefernceCount(m_guid));

	if (ImGui::Button("Apply Settings"))
	{
		GLuint p = m_geomFile.empty() ? LoadShaderProgram(m_vertFile, m_fragFile) : LoadShaderProgram(m_vertFile, m_fragFile, m_geomFile);
		if (p == 0) m_error = "NOT SAVED: Could not compile the shader program, check the code.";
		else {
			std::error_code ec;
			Json::Save(FileSystem::GetMetaPath(m_assetPath, ec).string().c_str(), *this);
			ResourceManager::Get().RegisterResource(*this);
		}
	}
}

std::string ShaderMeta::SaveLib() {
	std::error_code ec;
	fs::path directory = FileSystem::LibraryPath(ec) / std::to_string(m_guid);
	fs::remove_all(directory, ec);
	FileSystem::CrateDirIfNotExists(directory, ec);
	if (ec) return "";

	fs::path libPath = directory / fs::path(m_assetPath).filename().replace_extension(".shader");
	Json::Save(libPath.string().c_str(), *this);
	return libPath.string();
}