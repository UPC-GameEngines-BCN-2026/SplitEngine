#pragma once
#include <vector>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <SDL3/SDL.h>
#include "Engine/GameObject/GameObject.h"
#include "Engine/Components/MeshRenderer.h"

class Capsule : public GameObject
{
public:
	Capsule();

	void CreateCapsule(GLuint _shaderProgram, float _h = 1.0f, float _r = 0.5f, std::vector<float> _c = { 1.0f,1.0f,1.0f });

private:
	float h; //height
	float r; //radius
	std::vector<float> c; //color, default to white

	std::vector<GLfloat> verticesList;
	std::vector<GLint> indicesList;
	unsigned int NUM_INDICES = 0;
};