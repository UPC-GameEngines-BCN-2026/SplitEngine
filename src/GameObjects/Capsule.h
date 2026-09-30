#pragma once
#include <vector>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <SDL3/SDL.h>
#include "GameObject.h"

class Capsule : public GameObject
{
public:
	Capsule();

	bool Start();
	bool CreateCapsule(GLuint _shaderProgram, float _h = 2.0f, float _r = 1.0f, std::vector<float> _c = { 1.0f,1.0f,1.0f });
	bool Update(float dt, glm::mat4 projectionMatrix, glm::mat4 viewMatrix);
	bool Draw(float dt);
	bool CleanUp();

private:
	float h; //height
	float r; //radius

	float rot = 0.0f;
	bool increase = true;
};