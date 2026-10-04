#pragma once
#include "Component/Component.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

class Transform : public Component
{
public:
	Transform() { typeId = GetTypeId<Transform>(); }
	void Init() override {}
	void Start() override {}
	void PreUpdate(float dt) override {}
	void Update(float dt) override {}
	void PostUpdate(float dt) override {}
	void Render(const glm::mat4& view, const glm::mat4& projection) override {}
	void Destroy() override {}
	void DrawInspectorFields() override;
	glm::mat4 GetLocalMatrix() const;	// Gets the matrix relative to the parent
	glm::mat4 GetWorldMatrix() const;	// Gets the matrix to the world position

public:
	const Transform* parent = nullptr;

	glm::vec3 position	= { 0.0f,0.0f,0.0f };
	glm::vec3 rotation	= { 0.0f,0.0f,0.0f };
	glm::vec3 scale		= { 1.0f,1.0f,1.0f };
};