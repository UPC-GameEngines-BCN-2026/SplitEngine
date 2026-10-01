#pragma once
#include <vector>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <SDL3/SDL.h>
#include "GameObject.h"

class Cilynder : public GameObject
{
public:
	Cilynder();

	bool Start();
	bool CreateCilynder(GLuint _shaderProgram, int _sectorCount = 16, float _rT = 1.0f, float _rB = 1.0f, float _h = 2.0f, std::vector<float> _c = {1.0f,1.0f,1.0f});
	bool Update(float dt, glm::mat4 projectionMatrix, glm::mat4 viewMatrix);
	bool Draw(float dt);

private:
	int sectorCount; //sectors
	float rT; //radius top
	float rB; //radius base
	float h; //height

	std::vector<float> c; //color, default to white

	std::vector<GLfloat> verticesList;
	std::vector<GLint> indicesList;
	unsigned int NUM_INDICES = 0;

};