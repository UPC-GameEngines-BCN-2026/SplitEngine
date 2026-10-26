#pragma once
#include <vector>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <SDL3/SDL.h>
#include "Engine/GameObject/GameObject.h"

class Cone : public GameObject
{
public:
	Cone();

	void CreateCone(GLuint _shaderProgram, int _sectorCount = 16, float _r = 0.5f, float _h = 1.0f, std::vector<float> _c = { 1.0f,1.0f,1.0f });

private:
	int sectorCount; //sectors
	float r; //radius
	float h; //height

	std::vector<float> c; //color, default to white

	std::vector<GLfloat> verticesList;
	std::vector<GLint> indicesList;
	unsigned int NUM_INDICES = 0;

};