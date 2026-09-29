#pragma once
#include <vector>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <SDL3/SDL.h>

class Cube 
{
public:
	Cube();

	void Start(GLuint _shaderProgram);
	void Render();
	void Update(glm::mat4 projectionMatrix, glm::mat4 viewMatrix);
	void CleanUp();

	glm::vec3 position = { 0.0f, 0.0f, 0.0f };
	glm::vec3 rotation;
	glm::vec3 size;

private:
	std::vector<GLfloat> cuberVertices;
	std::vector<GLint> cubeIndices;
	unsigned int NUM_INDICES;
	GLuint VAO;
	GLuint VBO;
	GLuint EBO;

	GLuint modelViewProjLocation;
	GLint isOutlineLocation;
	GLint brightnessLocation;

	GLuint shaderProgram;

	glm::mat4 modelViewProj;

	float rot = 0.0f;
	bool increase = true;
};