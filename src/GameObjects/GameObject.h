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

private:
	
};