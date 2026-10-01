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
	GameObject();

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

	virtual bool Awake();
	virtual bool Start();
	virtual bool Update(float dt);
	virtual bool Draw(const glm::mat4& view, const glm::mat4& projection);
	virtual bool CleanUp();
	virtual bool Destroy();

	virtual void BindVAO();

	virtual void Translate(glm::vec3 delta) { transform.position += delta; }
	virtual void Rotate(glm::vec3 eulerDegrees) { transform.rotation += eulerDegrees; }
	virtual void Scale(glm::vec3 scale) { transform.scale *= scale; }

private:
	// Gets the ubication of the uniforms only the first time as it is slow
	void CacheUniforms();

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