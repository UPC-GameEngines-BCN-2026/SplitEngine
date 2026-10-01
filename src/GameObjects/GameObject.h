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
#include <memory>
#include <string>

#include "Components/Transform.h"
#include "Components/Component.h"

#define PI 3.1415926535

class GameObject
{
public:
	GameObject() {}

	template<typename T, typename... Args>
	T* AddComponent(Args&&... args)
	{
		static_assert(std::is_base_of<Component, T>::value);

		auto component = std::make_unique<T>(std::forward<Args>(args)...);
		component->owner = this;
		component->typeId = GetComponentTypeId<T>();

		T* ptr = component.get();

		components.push_back(std::move(component));
		return ptr;
	}

	template<typename T>
	T* GetComponent()
	{
		const ComponentTypeId id = GetComponentTypeId<T>();
		for (auto& c : components)
			if (c->typeId == id)
				return static_cast<T*>(c.get());
		return nullptr;
	}

	virtual bool Awake()
	{
		for (auto& c : components)
			if (c->enabled)
				c->Awake();
		return true;
	}

	virtual bool Start()
	{
		for (auto& c : components) 
			if (c->enabled)
				c->Start();
		return true;
	}

	virtual bool Update(float dt)
	{
		for (auto& c : components)
			if (c->enabled) 
				c->Update(dt);
		return true;
	}

	virtual bool Draw(const glm::mat4& view, const glm::mat4& projection)
	{
		if (VAO == 0 || shaderProgram == 0) return true;

		CacheUniforms();

		// Transforms local space to world
		modelViewProj = projection * view * transform.GetWorldMatrix();

		glUseProgram(shaderProgram);
		glUniformMatrix4fv(modelViewProjLocation, 1, GL_FALSE, glm::value_ptr(modelViewProj));
		glUniform1f(isOutlineLocation, 0.0f);
		glUniform1f(brightnessLocation, 1.0f);

		glBindVertexArray(VAO);
		glDrawElements(GL_TRIANGLES, NUM_INDICES, GL_UNSIGNED_INT, 0);
		return true;
	}

	virtual bool CleanUp()
	{
		for (auto& c : components) c->OnDestroy();
		components.clear();

		// Shaderprogram is shared so is not destroyed here
		if (VAO) { glDeleteVertexArrays(1, &VAO); VAO = 0; }
		if (VBO) { glDeleteBuffers(1, &VBO); VBO = 0; }
		if (EBO) { glDeleteBuffers(1, &EBO); EBO = 0; }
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

		// Unlink VAO
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));

		glBindBuffer(GL_ARRAY_BUFFER, 0);
		glBindVertexArray(0);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

		// Enable depth test
		glEnable(GL_DEPTH_TEST);
		NUM_INDICES = (unsigned int)indicesList.size();
	}

	virtual void Translate(glm::vec3 delta) { transform.position += delta; }
	virtual void Rotate(glm::vec3 eulerDegrees) { transform.rotation += eulerDegrees; }
	virtual void Scale(glm::vec3 scale) { transform.scale *= scale; }

private:
	// Gets the ubication of the uniforms only the first time as it is slow
	void CacheUniforms()
	{
		if (modelViewProjLocation >= 0) return;

		modelViewProjLocation = glGetUniformLocation(shaderProgram, "modelViewProj");
		isOutlineLocation = glGetUniformLocation(shaderProgram, "isOutline");
		brightnessLocation = glGetUniformLocation(shaderProgram, "brightness");
	}

public:
	bool active = true;

	std::string name = "GameObject";

	Transform transform;

	std::vector<float> c; //color

	std::vector<GLfloat> verticesList;
	std::vector<GLint> indicesList;

	unsigned int NUM_INDICES = 0;
	GLuint VAO = 0;
	GLuint VBO = 0;
	GLuint EBO = 0;

	GLint modelViewProjLocation = -1;
	GLint isOutlineLocation = -1;
	GLint brightnessLocation = -1;

	glm::mat4 modelViewProj = glm::mat4(1.0f);
	GLuint shaderProgram = 0;

	glm::mat4 modelMatrix;

private:
	std::vector<std::unique_ptr<Component>> components;
};