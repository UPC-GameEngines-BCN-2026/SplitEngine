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
#include "Components/Render.h"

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
		if (GetComponent<Render>() == NULL) return true;
		GetComponent<Render>()->Draw(view,projection);
		return true;
	}

	virtual bool CleanUp()
	{
		for (auto& c : components) c->OnDestroy();
		components.clear();


		return true;
	}

	virtual bool Destroy()
	{
		return true;
	}


	virtual void Translate(glm::vec3 delta) { transform.position += delta; }
	virtual void Rotate(glm::vec3 eulerDegrees) { transform.rotation += eulerDegrees; }
	virtual void Scale(glm::vec3 scale) { transform.scale *= scale; }

private:


public:
	bool active = true;

	std::string name = "GameObject";

	Transform transform;


private:
	std::vector<std::unique_ptr<Component>> components;
};