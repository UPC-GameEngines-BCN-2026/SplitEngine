#pragma once
#include <vector>
#include <glad/glad.h>

class Config {
public:

	Config() {}
	inline static int targetFrameRate = 60;
	inline static std::vector<float> fps_log;
	inline static std::vector<float> ms_log;
	inline static float dt;
	inline static int currentFPS;
	inline static GLuint shaderProgram;
	inline static GLuint spriteShaderProgram;
	inline static GLuint meshShaderProgram;
};