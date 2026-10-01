#pragma once
#include <vector>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <SDL3/SDL.h>
#include "GameObject.h"

class Cube : public GameObject
{
public:
	Cube();

	bool Start();
	bool CreateCube(GLuint _shaderProgram, float _h = 1.0f, float _w = 1.0f, float _d = 1.0f, std::vector<float> _c = {1.0f,1.0f,1.0f});
	bool Update(float dt, glm::mat4 projectionMatrix, glm::mat4 viewMatrix);
	bool Draw(float dt);

private:
	float h; //height
	float w; //width
	float d; //depth

	std::vector<float> c; //color, default to white

	std::vector<GLfloat> verticesList;
	std::vector<GLint> indicesList;
	unsigned int NUM_INDICES = 0;
};