#pragma once
#include "Component/Component.h"
#include <glm/glm.hpp>
#include <glad/glad.h>
#include <SDL3/SDL.h>
#include <vector>

class Renderer : public Component
{
public:
	Renderer();
	virtual void Init() override;
	virtual void Start() override;
	virtual void PreUpdate(float dt) override;
	virtual void Update(float dt) override;
	virtual void PostUpdate(float dt) override;
	virtual void Render(const glm::mat4& view, const glm::mat4& projection) override;
	virtual void Destroy() override;
	void BindVAO();
	void CacheUniforms();


public:
	std::vector<float> c; //color

	GLuint VAO = 0;
	GLuint VBO = 0;
	GLuint EBO = 0;

	GLint modelViewProjLocation = -1;
	GLint isOutlineLocation = -1;
	GLint brightnessLocation = -1;

	glm::mat4 modelViewProj = glm::mat4(1.0f);
	GLuint shaderProgram = 0;

	std::vector<GLfloat> verticesList;
	std::vector<GLint> indicesList;
	unsigned int NUM_INDICES = 0;

	glm::mat4 modelMatrix;
};