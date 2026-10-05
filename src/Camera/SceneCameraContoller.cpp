#include "SceneCameraContoller.h"
#include "PrintLog/Log.h"

#include <imgui.h>
#include <Math/Vector3.h>
#include <Math/Mathf.h>
#include <Input/Input.h>

SceneCameraController::SceneCameraController()
{
	UpdateOrbitPosition();
}

void SceneCameraController::Update(const CameraInput& input, float deltaTime)
{
	if (Input::GetMouseButtonDown(SDL_BUTTON_LEFT)) LOG("Click");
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

void SceneCameraController::FocusOnTarget(const Vector3& point, float newDistance)
{
	target = point;
	distance = Mathf::Clamp(newDistance, minDistance, maxDistance);
	UpdateOrbitPosition();
}

Matrix4x4 SceneCameraController::GetViewMatrix() const
{
	return Matrix4x4::LookAt(position, target, GetUp());
}

void SceneCameraController::Orbit(float deltaX, float deltaY)
{
	const float yawAmount = -deltaX * mouseSensitivity;
	const float pitchAmount = deltaY * mouseSensitivity;

	orientation = Quaternion::AngleAxis(yawAmount, Vector3::up) * orientation; // Yaw
	orientation = orientation * Quaternion::AngleAxis(pitchAmount, Vector3::right); // Pitch
	orientation = orientation.normalized();

	UpdateOrbitPosition();
}

void SceneCameraController::Pan(float deltaX, float deltaY)
{
	Vector3 right	= GetRight();
	Vector3 up	= GetUp();

	const float speed = panSpeed * distance; // Pan speed scales with distance to target

	target += right * deltaX * speed;
	target += up * deltaY * speed;

	UpdateOrbitPosition();
}

void SceneCameraController::Zoom(float deltaZoom)
{
	distance *= (1.0f + zoomSpeed * deltaZoom); // Zoom speed scales with distance to target
	distance = Mathf::Clamp(distance, minDistance, maxDistance);

	UpdateOrbitPosition();
}

void SceneCameraController::UpdateOrbitPosition()
{
	position = target - GetForward() * distance;
}