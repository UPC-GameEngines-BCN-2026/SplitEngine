#pragma once
#include <vector>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <SDL3/SDL.h>
#include "GameObject/GameObject.h"

class Plane : public GameObject
{
public:
	Plane();

	void Start() override;
	void CreatePlane(GLuint _shaderProgram, float _w = 1.0f, float _d = 1.0f, std::vector<float> _c = { 1.0f,1.0f,1.0f });
	void Update(float dt) override;
	void Render(const glm::mat4& view, const glm::mat4& projection) override;

private:
	float w; //width
	float d; //depth

	std::vector<float> c; //color, default to white

	std::vector<GLfloat> verticesList;
	std::vector<GLint> indicesList;
	unsigned int NUM_INDICES = 0;
};