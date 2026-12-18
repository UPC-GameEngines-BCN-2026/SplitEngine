#include "Shader.h"
#include <Utility/ShaderUtils.h>
#include <PrintLog/Log.h>

namespace Engine
{
	std::unique_ptr<Shader> Shader::FromFiles(const char* vert, const char* frag, const char* geom)
	{
		GLuint p = geom ? LoadShaderProgram(vert, frag, geom) : LoadShaderProgram(vert, frag);
		if (p == 0) LOG_ERROR("Could not load shader: ", vert);
		return std::make_unique<Shader>(p);
	}
}