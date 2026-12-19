#include "ShaderUtils.h"
#include <PrintLog/Log.h>
#include <fstream>
#include <sstream>

namespace Engine
{
	static GLuint CompileShader(GLenum type, const std::string& path)
	{
		std::ifstream file(path);
		if (!file.is_open())
		{
			LOG_ERROR("Shader file not found: ", path);
			return 0;
		}

		std::stringstream buffer;
		buffer << file.rdbuf();
		std::string source = buffer.str();
		const char* src = source.c_str();

		GLuint shader = glCreateShader(type);
		glShaderSource(shader, 1, &src, nullptr);
		glCompileShader(shader);

		GLint compiles = 0;
		glGetShaderiv(shader, GL_COMPILE_STATUS, &compiles);
		if (!compiles)
		{
			char infoLog[1024];
			glGetShaderInfoLog(shader, sizeof(infoLog), nullptr, infoLog);
			//LOG_ERROR("Shader compile error in ", path, ": ", infoLog);
			LOG_ERROR("Shader compile error in ", path);
			glDeleteShader(shader);
			return 0;
		}
		return shader;
	}

	GLuint LoadShaderProgram(const std::string& vertexPath, const std::string& fragmentPath)
	{
		GLuint vs = CompileShader(GL_VERTEX_SHADER, vertexPath);
		GLuint fs = CompileShader(GL_FRAGMENT_SHADER, fragmentPath);
		if (vs == 0 || fs == 0)
		{
			glDeleteShader(vs);
			glDeleteShader(fs);

			return 0;
		}

		GLuint program = glCreateProgram();
		glAttachShader(program, vs);
		glAttachShader(program, fs);
		glLinkProgram(program);

		glDeleteShader(vs);
		glDeleteShader(fs);

		GLint compiles = 0;
		glGetProgramiv(program, GL_LINK_STATUS, &compiles);
		if (!compiles)
		{
			char infoLog[1024];
			glGetProgramInfoLog(program, sizeof(infoLog), nullptr, infoLog);
			LOG_ERROR("Shader link error: ", infoLog);
			glDeleteProgram(program);
			return 0;
		}
		return program;
	}

	GLuint LoadShaderProgram(const std::string& vertexPath, const std::string& fragmentPath, const std::string& geometryPath)
	{
		GLuint vs = CompileShader(GL_VERTEX_SHADER, vertexPath);
		GLuint fs = CompileShader(GL_FRAGMENT_SHADER, fragmentPath);
		GLuint gs = CompileShader(GL_GEOMETRY_SHADER, geometryPath);
		if (vs == 0 || fs == 0)
		{
			glDeleteShader(vs);
			glDeleteShader(fs);
			glDeleteShader(gs);

			return 0;
		}

		GLuint program = glCreateProgram();
		glAttachShader(program, vs);
		glAttachShader(program, fs);
		glAttachShader(program, gs);
		glLinkProgram(program);

		glDeleteShader(vs);
		glDeleteShader(fs);
		glDeleteShader(gs);

		GLint compiles = 0;
		glGetProgramiv(program, GL_LINK_STATUS, &compiles);
		if (!compiles)
		{
			char infoLog[1024];
			glGetProgramInfoLog(program, sizeof(infoLog), nullptr, infoLog);
			LOG_ERROR("Shader link error: ", infoLog);
			glDeleteProgram(program);
			return 0;
		}
		return program;
	}
}