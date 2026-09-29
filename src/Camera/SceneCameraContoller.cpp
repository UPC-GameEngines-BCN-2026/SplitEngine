#include "SceneCameraContoller.h"
#include "Utility/Log.h"

#include <glm/gtc/matrix_transform.hpp>
#include <imgui.h>

SceneCameraController::SceneCameraController()
{
	UpdateOrbitPosition();
}

void SceneCameraController::Update(const CameraInput& input, float deltaTime)
{
	if (input.orbit)			Orbit(input.mouseDelta.x, input.mouseDelta.y);
	else if (input.pan)			Pan(input.mouseDelta.x, input.mouseDelta.y);
	if (input.wheel != 0.0f)	Zoom(input.wheel);
}

void SceneCameraController::SetViewportSize(float width, float height)
{
	if (width <= 0.0f || height <= 0.0f)
	{
		LOG_ERROR("Viewport size must be positive.");
		return;
	}

	camera.SetAspectRatio(width / height);
}

void SceneCameraController::FocusOnTarget(const glm::vec3& point, float distance)
{
	target = point;
	distance = glm::clamp(distance, minDistance, maxDistance);
	UpdateOrbitPosition();
}

glm::mat4 SceneCameraController::GetViewMatrix() const
{
	return glm::lookAt(position, target, GetUp());
}

void SceneCameraController::Orbit(float deltaX, float deltaY)
{
	const float yawAmount = -deltaX * mouseSensitivity;
	const float pitchAmount = deltaY * mouseSensitivity;

	const glm::quat yawRotation = glm::angleAxis(glm::radians(yawAmount), glm::vec3(0.0f, 1.0f, 0.0f));
	orientation = glm::normalize(yawRotation * orientation);

	const glm::vec3 right = GetRight();
	const glm::quat pitchRotation = glm::angleAxis(glm::radians(pitchAmount), right);
	orientation = glm::normalize(pitchRotation * orientation);

	UpdateOrbitPosition();
}

void SceneCameraController::Pan(float deltaX, float deltaY)
{
	glm::vec3 right	= GetRight();
	glm::vec3 up	= GetUp();

	const float speed = panSpeed * distance; // Pan speed scales with distance to target

	target += right * deltaX * speed;
	target += up * deltaY * speed;

	UpdateOrbitPosition();
}

void SceneCameraController::Zoom(float deltaZoom)
{
	distance *= (1.0f + zoomSpeed * deltaZoom); // Zoom speed scales with distance to target
	distance = glm::clamp(distance, minDistance, maxDistance);

	UpdateOrbitPosition();
}

void SceneCameraController::UpdateOrbitPosition()
{
	position = target - GetForward() * distance;
}