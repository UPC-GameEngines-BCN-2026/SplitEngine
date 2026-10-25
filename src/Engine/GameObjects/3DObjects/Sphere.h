#pragma once
#include <vector>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <SDL3/SDL.h>
#include "Engine/GameObject/GameObject.h"

class Sphere : public GameObject
{
public:
	Sphere();

	void CreateSphere(GLuint _shaderProgram, int _stackCount = 16, int _sectorCount = 32, float _r = 0.5f, std::vector<float> _c = { 1.0f,1.0f,1.0f });

private:
	int sectorCount; //sectors
	int stackCount; //stacks
	float r; //radius

	std::vector<float> c; //color, default to white

	std::vector<GLfloat> verticesList;
	std::vector<GLint> indicesList;
	unsigned int NUM_INDICES = 0;
};