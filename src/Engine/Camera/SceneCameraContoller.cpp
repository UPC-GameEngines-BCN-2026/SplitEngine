#include "SceneCameraContoller.h"
#include "Engine/PrintLog/Log.h"

#include <imgui.h>
#include <Engine/Math/Vector3.h>
#include <Engine/Math/Mathf.h>
#include <Engine/Input/Input.h>

SceneCameraController::SceneCameraController()
{
	position.y = 1.5f;
	UpdateTargetFromPosition();
	UpdateOrbitPosition();
}

void SceneCameraController::Update(const CameraInput& input, float deltaTime)
{
	if (input.rotate)
	{
		LookAround(input.mouseDelta);
		MoveWASD(deltaTime);
	}
	else if (input.orbit) Orbit(input.mouseDelta);
	else if (input.pan)   Pan(input.mouseDelta);

	if (!input.rotate && input.wheel != 0.0f) Zoom(input.wheel);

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
			averageScale += s->transform->scale;
		}
		targetPosition /= selection.size();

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

void SceneCameraController::LookAround(Vector2 deltaMouse)
{
	ApplyRotation(deltaMouse);
	UpdateTargetFromPosition();
}

void SceneCameraController::MoveWASD(float dt)
{
	Vector3 dir = Vector3::zero;

	if (Input::GetKey(SDL_SCANCODE_W))		dir += GetForward();
	if (Input::GetKey(SDL_SCANCODE_A))		dir += GetRight();
	if (Input::GetKey(SDL_SCANCODE_S))		dir -= GetForward();
	if (Input::GetKey(SDL_SCANCODE_D))		dir -= GetRight();

	if (Input::GetKey(SDL_SCANCODE_SPACE))	dir += GetUp();
	if (Input::GetKey(SDL_SCANCODE_LALT) && 
		Input::GetKey(SDL_SCANCODE_LSHIFT))	dir -= GetUp();

	if (dir.LengthSquared() < 0.0001f) return;

	float speed = moveSpeed * Input::GetKey(SDL_SCANCODE_LSHIFT) ? moveMultiplier : 1.0f;

	position += dir.normalized() * speed * dt;
	UpdateTargetFromPosition();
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
	ApplyRotation(delta);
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

void SceneCameraController::ApplyRotation(Vector2 delta)
{
	const float yawAmount = -delta.x * mouseSensitivity;
	const float pitchAmount = delta.y * mouseSensitivity;

	orientation = Quaternion::AngleAxis(yawAmount, Vector3::up) * orientation; // Yaw
	orientation = orientation * Quaternion::AngleAxis(pitchAmount, Vector3::right); // Pitch
	orientation = orientation.normalized();
}

void SceneCameraController::UpdateTargetFromPosition()
{
	target = position + GetForward() * distance;
}