#pragma once
#include <glm/glm.hpp>

class Transform
{
public:
	Transform();

	glm::mat4 GetWolrdMatrix() const;

public:
	glm::vec3 position = { 0.0f,0.0f,0.0f };
	glm::vec3 rotation = { 0.0f,0.0f,0.0f };
	glm::vec3 scale = { 1.0f,1.0f,1.0f };
};