#pragma once
#include <vector>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <SDL3/SDL.h>
#include "GameObject.h"

class Sphere : public GameObject
{
public:
	Sphere();

	bool Start();
	bool CreateSphere(GLuint _shaderProgram, int _stackCount = 16, int _sectorCount = 32, float _r = 1.0f, std::vector<float> _c = { 1.0f,1.0f,1.0f });
	bool Update(float dt, glm::mat4 projectionMatrix, glm::mat4 viewMatrix);
	bool Draw(float dt);

private:
	int sectorCount; //sectors
	int stackCount; //stacks
	float r; //radius

	std::vector<float> c; //color, default to white

	std::vector<GLfloat> verticesList;
	std::vector<GLint> indicesList;
	unsigned int NUM_INDICES = 0;
};