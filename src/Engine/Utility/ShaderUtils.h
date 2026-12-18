#pragma once
#include <glad/glad.h>
#include <string>

namespace Engine
{
	// Loads a shader program from vertex and fragment shader files
	GLuint LoadShaderProgram(const std::string& vertexPath, const std::string& fragmentPath);
	GLuint LoadShaderProgram(const std::string& vertexPath, const std::string& fragmentPath, const std::string& geometryPath);
}