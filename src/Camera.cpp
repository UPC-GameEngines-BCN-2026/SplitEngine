#include "Camera.h"
#include "Utility/Log.h"

#include <glm/gtc/matrix_transform.hpp>
#include <imgui.h>

Camera::Camera()
{
	UpdateOrbitPosition();
}

void Camera::Update(float deltaTime)
{
	ImGuiIO& io = ImGui::GetIO();

	float dx = io.MouseDelta.x;
	float dy = io.MouseDelta.y;

	// Orbit
	if (io.KeyAlt && ImGui::IsMouseDown(ImGuiMouseButton_Left))
	{
		Orbit(dx, dy);
	}

	// Pan
	else if (ImGui::IsMouseDown(ImGuiMouseButton_Middle))
	{
		Pan(dx, dy);
	}

	// Zoom
	if (io.MouseWheel != 0.0f)
	{
		Zoom(io.MouseWheel);
	}
}

void Camera::Orbit(float deltaX, float deltaY)
{
	yaw += deltaX * mouseSensitivity;
	pitch += deltaY * mouseSensitivity;

	if (pitch > 89.0f) pitch = 89.0f;
	if (pitch < -89.0f) pitch = -89.0f;

	UpdateOrbitPosition();
}

void Camera::Pan(float deltaX, float deltaY)
{
	glm::vec3 forward = glm::normalize(target - position);
	glm::vec3 right = glm::normalize(glm::cross(forward, up));
	glm::vec3 cameraUp = glm::normalize(glm::cross(right, forward));

	target -= right * deltaX * panSpeed;
	target += cameraUp * deltaY * panSpeed;

	UpdateOrbitPosition();
}

void Camera::Zoom(float deltaZoom)
{
	distance -= deltaZoom * zoomSpeed;

	if (distance < 0.5f) distance = 0.5f;		// Prevents the camera from getting too close to the target
	if (distance > 100.0f) distance = 100.0f;	// Prevents the camera from getting too far from the target

	UpdateOrbitPosition();
}

void Camera::UpdateOrbitPosition()
{
	glm::vec3 offset{};

	offset.x = distance * cos(glm::radians(yaw)) * cos(glm::radians(pitch));
	offset.y = distance * sin(glm::radians(pitch));
	offset.z = distance * sin(glm::radians(yaw)) * cos(glm::radians(pitch));

	position = target + offset;
}

void Camera::SetViewportSize(float width, float height)
{
	viewportWidth = width;
	viewportHeight = height;
}

glm::mat4 Camera::GetViewMatrix() const
{ return glm::lookAt(position, target, up); }

glm::mat4 Camera::GetProjectionMatrix(float aspectRatio) const
{ return glm::perspective(glm::radians(fieldOfView), aspectRatio, nearPlane, farPlane); }

glm::vec3 Camera::GetPosition() const { return position; }