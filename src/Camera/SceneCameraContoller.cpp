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
	if (input.rotate)				Rotate(input.mouseDelta);
	if (input.freeMove)				MoveWASD();
	else if (input.wheel != 0.0f)	Zoom(input.wheel);

	if (input.orbit)				Orbit(input.mouseDelta);
	else if (input.pan)				Pan(input.mouseDelta);

	if (input.focus)
	{
		auto& selection = SelectionManager::Get().GetSelection();
		FocusOnTarget(selection);
	}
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

void SceneCameraController::FocusOnTarget(const std::vector<std::shared_ptr<GameObject>> selection)
{
	Vector3 targetPosition = Vector3::zero;
	Vector3 averageScale = Vector3::zero;

	float nearPos = nearZoomDistance;
	float farPos = farZoomDistance;

	if (!selection.empty())
	{
		for (auto& s : selection)
		{
			targetPosition += s->transform->position;
			targetPosition /= selection.size();

			averageScale += s->transform->scale;
			//averageScale /= selection.size();
		}

		nearPos *= averageScale.LengthSquared() * 0.1f;
		farPos *= averageScale.LengthSquared() * 0.1f;
	}

	if (target == targetPosition)
	{
		if (distance == nearPos) distance = farPos;
		else distance = nearPos;
	}
	else distance = farPos;

	target = targetPosition;
	UpdateOrbitPosition();
}

void SceneCameraController::MoveWASD()
{
	float multiplier = Input::GetKey(SDL_SCANCODE_LSHIFT) ? 0.3f : 0.6f;

	if (Input::GetKey(SDL_SCANCODE_W)) target += GetForward() * multiplier;
	if (Input::GetKey(SDL_SCANCODE_A)) target += GetRight() * multiplier;
	if (Input::GetKey(SDL_SCANCODE_S)) target -= GetForward() * multiplier;
	if (Input::GetKey(SDL_SCANCODE_D)) target -= GetRight() * multiplier;

	UpdateOrbitPosition();
}

void SceneCameraController::Rotate(Vector2 delta)
{
	target -= GetRight() * delta.x * 0.03f;
	target -= GetUp() * delta.y * 0.03f;
}

Matrix4x4 SceneCameraController::GetViewMatrix() const
{
	return Matrix4x4::LookAt(position, target, GetUp());
}

void SceneCameraController::Orbit(Vector2 delta)
{
	const float yawAmount = -delta.x * mouseSensitivity;
	const float pitchAmount = delta.y * mouseSensitivity;

	orientation = Quaternion::AngleAxis(yawAmount, Vector3::up) * orientation; // Yaw
	orientation = orientation * Quaternion::AngleAxis(pitchAmount, Vector3::right); // Pitch
	orientation = orientation.normalized();

	UpdateOrbitPosition();
}

void SceneCameraController::Pan(Vector2 delta)
{
	Vector3 right	= GetRight();
	Vector3 up	= GetUp();

	const float speed = panSpeed * distance; // Pan speed scales with distance to target

	target += right * delta.x * speed;
	target += up * delta.y * speed;

	UpdateOrbitPosition();
}

void SceneCameraController::Zoom(float deltaZoom)
{
	distance *= (1.0f + zoomSpeed * deltaZoom); // Zoom speed scales with distance to target

	UpdateOrbitPosition();
}

void SceneCameraController::UpdateOrbitPosition()
{
	position = target - GetForward() * distance;
}