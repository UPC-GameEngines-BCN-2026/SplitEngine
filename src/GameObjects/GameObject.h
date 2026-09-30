#pragma once
#include <vector>

// OpenGL
#include <glad/glad.h>
#include <SDL3/SDL.h>

// GLM
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

// ImGui
#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_opengl3.h"
#include "imgui_internal.h"

#include "ImGuizmo.h"

#define PI 3.1415926535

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
		modelViewProj = projectionMatrix * viewMatrix * modelMatrix;
		return true;
	}

	virtual bool Draw(float dt)
	{
		// Use shader program & bind VAO
    glUseProgram(shaderProgram);
    glUniformMatrix4fv(modelViewProjLocation, 1, GL_FALSE, glm::value_ptr(modelViewProj));
    glUniform1f(isOutlineLocation, 0.0f);  // set the value
    glUniform1f(brightnessLocation, 1.0f); // Set the brightness value

    glBindVertexArray(VAO);

    //Draw Cube
    glDrawElements(GL_TRIANGLES, NUM_INDICES, GL_UNSIGNED_INT, 0);
    return true;
	}

	virtual bool CleanUp()
	{
		// Delete VAO, VBO and shader program
		glDeleteVertexArrays(1, &VAO);
		glDeleteBuffers(1, &VBO);
		glDeleteBuffers(1, &EBO);
		glDeleteProgram(shaderProgram);
		return true;
	}

	virtual bool Destroy()
	{
		return true;
	}

	virtual void BindVAO() 
	{

		glGenVertexArrays(1, &VAO);

		glGenBuffers(1, &VBO);

		glGenBuffers(1, &EBO);

		// Bind VAO and VBO
		glBindVertexArray(VAO);

		// Link GL_ARRAY_BUFFER to vertices data
		glBindBuffer(GL_ARRAY_BUFFER, VBO);
		glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat) * verticesList.size(), verticesList.data(), GL_STATIC_DRAW);

		// Link GL_ELEMENT_ARRAY_BUFFER to indices data
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(GLint) * indicesList.size(), indicesList.data(), GL_STATIC_DRAW);

		// Define Vertex layout and set attribute index
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);

		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));

		// Unlink VAO
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		glBindVertexArray(0);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

		// Enable depth test
		glEnable(GL_DEPTH_TEST);
	}

	virtual void Translate(glm::vec3 _position) 
	{
		modelMatrix = glm::translate(modelMatrix, position);                                  
	}

	virtual void Rotate(glm::vec3 _rotation)
	{
		modelMatrix = glm::rotate(modelMatrix, glm::radians(0.0f), _rotation); 
	}

	virtual void Scale(glm::vec3 _scale) 
	{
		modelMatrix = glm::scale(modelMatrix, _scale);
	}


public:

	bool active = true;

	glm::vec3 position = { 0.0f,0.0f,0.0f };
	glm::vec3 rotation = { 0.0f,0.0f,0.0f };
	glm::vec3 scale = { 1.0f,1.0f,1.0f };

	std::vector<float> c; //color

	std::vector<GLfloat> verticesList;
	std::vector<GLint> indicesList;
	unsigned int NUM_INDICES;

	GLuint VAO;
	GLuint VBO;
	GLuint EBO;

	GLuint modelViewProjLocation;
	GLint isOutlineLocation;
	GLint brightnessLocation;

	glm::mat4 modelViewProj;

	GLuint shaderProgram;

	glm::mat4 modelMatrix;

private:
	
};