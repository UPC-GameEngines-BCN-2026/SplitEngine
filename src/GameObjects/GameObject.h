#pragma once
#include <vector>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <SDL3/SDL.h>

class GameObject
{
public:

	GameObject() {}

	virtual bool Awake()
	{
		return true;
	}

	virtual bool Start()
	{
		return true;
	}

	virtual bool Update(float dt, glm::mat4 projectionMatrix, glm::mat4 viewMatrix)
	{
		return true;
	}

	virtual bool Draw(float dt)
	{
		return true;
	}

	virtual bool CleanUp()
	{
		return true;
	}

	virtual bool Destroy()
	{
		return true;
	}


public:

	bool active = true;

	glm::vec3 position = { 0.0f,0.0f,0.0f };
	glm::vec3 rotation = { 0.0f,0.0f,0.0f };
	glm::vec3 size;

	std::vector<float> c; //color

	std::vector<GLfloat> cuberVertices;
	std::vector<GLint> cubeIndices;
	unsigned int NUM_INDICES;

	GLuint VAO;
	GLuint VBO;
	GLuint EBO;

	GLuint modelViewProjLocation;
	GLint isOutlineLocation;
	GLint brightnessLocation;

	glm::mat4 modelViewProj;

	GLuint shaderProgram;

private:
	
};