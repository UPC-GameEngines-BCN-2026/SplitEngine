#pragma once
#include <vector>
#include <glad/glad.h>

class Config {
public:
	Config() {}

	inline static GLuint shaderProgram;
	inline static GLuint spriteShaderProgram;
	inline static GLuint meshShaderProgram;
	inline static GLuint normalsShaderProgram;
	inline static GLuint colorShaderProgram;
	inline static GLuint outlineShaderProgram;
	inline static GLuint gridShaderProgram;
};