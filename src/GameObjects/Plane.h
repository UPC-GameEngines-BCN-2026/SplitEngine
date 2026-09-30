#pragma once
#include <vector>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <SDL3/SDL.h>
#include "GameObject.h"

class Plane : public GameObject
{
public:
	Plane();

	bool Start();
	bool CreatePlane(GLuint _shaderProgram, float _w = 1.0f, float _d = 1.0f, std::vector<float> _c = { 1.0f,1.0f,1.0f });
	bool Update(float dt, glm::mat4 projectionMatrix, glm::mat4 viewMatrix);
	bool Draw(float dt);
	bool CleanUp();

private:
	float w; //width
	float d; //depth

	float rot = 0.0f;
	bool increase = true;
};