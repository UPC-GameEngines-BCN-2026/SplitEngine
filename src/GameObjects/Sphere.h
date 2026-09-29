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
	bool CleanUp();

private:
	int sectorCount; //sectors
	int stackCount; //stacks
	float r; //radius

	float rot = 0.0f;
	bool increase = true;
};