#pragma once
#include <vector>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <SDL3/SDL.h>
#include "GameObject/GameObject.h"
#include "Components/Renderer.h"

class Capsule : public GameObject
{
public:
	Capsule();

	void Start() override;
	bool CreateCapsule(GLuint shaderProgram, float _h = 2.0f, float _r = 1.0f, std::vector<float> _c = { 1.0f,1.0f,1.0f });
	void Update(float dt) override;
	void Render(const glm::mat4& view, const glm::mat4& projection) override;

private:
	float h; //height
	float r; //radius
	std::vector<float> c; //color, default to white

	std::vector<GLfloat> verticesList;
	std::vector<GLint> indicesList;
	unsigned int NUM_INDICES = 0;
	
};