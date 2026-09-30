#pragma once
#include <Camera/Camera.h>
#include <Transform.h>

class CameraComponent
{
public:
	Camera camera;

	glm::mat4 GetViewMatrix(const Transform& parentTranform) const
	{
		return Camera::ViewFromTransform(parentTranform.GetWolrdMatrix());
	}
};