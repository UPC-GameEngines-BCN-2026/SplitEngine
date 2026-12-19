#include "Shader.h"
#include <Utility/ShaderUtils.h>
#include <Utility/Json.h>
#include <PrintLog/Log.h>

namespace Engine
{
	const std::unordered_set<fs::path> Shader::shaderExtensions = { ".vert", ".frag", ".geom", ".shader" };

	void Shader::Release() {
		Unbind();
		if (id) glDeleteProgram(id);
		id = 0;
		cache.clear();
	}

	std::shared_ptr<Shader> Shader::FromFile(std::string libPath)
	{
		ShaderMeta source = Json::Load<ShaderMeta>(libPath.c_str());
		std::string vert = source.m_vertFile;
		std::string frag = source.m_fragFile;
		std::string geom = source.m_geomFile;
		GLuint p = geom.empty() ? LoadShaderProgram(vert, frag) : LoadShaderProgram(vert, frag, geom);
		if (p == 0) LOG_ERROR("Could not load shader: ", vert);
		return std::make_shared<Shader>(p, fs::path(source.m_assetPath).stem().string(), source.m_assetPath);
	}
}