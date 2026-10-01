#include "Camera.h"
#include "PrintLog/Log.h"

#include <glm/gtc/matrix_transform.hpp>

void Camera::SetProjectionType(ProjectionType type)
{
	projectionType = type;
	projectionDirty = true;
}

void Camera::SetFieldOfView(float fov)
{
	fieldOfView = glm::clamp(fov, 1.0f, 179.0f); // Clamp to avoid extreme FOV values
	projectionDirty = true;
}

void Camera::SetClipPlanes(float nPlane, float fPlane)
{
	nearPlane = glm::max(nPlane, 0.01f); // Ensure near plane is positive
	farPlane = glm::max(fPlane, nearPlane + 0.01f); // Ensure far plane is greater than near plane
	projectionDirty = true;
}

void Camera::SetOrthographicSize(float halfHeight)
{
	orthographicSize = glm::max(halfHeight, 0.01f); // Ensure orthographic size is positive
	projectionDirty = true;
}

void Camera::SetAspectRatio(float aspect)
{
	if (aspect <= 0.0f)
	{
		LOG_ERROR("Aspect ratio must be positive.");
		return;
	}
	
	aspectRatio = aspect;
	projectionDirty = true;
}

const glm::mat4& Camera::GetProjectionMatrix() const
{
	if (projectionDirty)
	{
		RebuildProjection();
		projectionDirty = false;
	}
	return projectionMatrix;
}

glm::mat4 Camera::ViewFromTransform(const glm::mat4& transform) { return glm::inverse(transform); }

void Camera::RebuildProjection() const
{
	if (projectionType == ProjectionType::Perspective)
	{
		projectionMatrix = glm::perspective(glm::radians(fieldOfView), aspectRatio, nearPlane, farPlane);
	}

	else
	{
		const float halfWidth = orthographicSize * aspectRatio;
		projectionMatrix = glm::ortho(-halfWidth, halfWidth, -orthographicSize, orthographicSize, nearPlane, farPlane);
	}
}
