#include "SceneCameraContoller.h"
#include "PrintLog/Log.h"
#include <Math/Vector3.h>
#include <Math/Mathf.h>
#include <Input/Input.h>

#include <imgui.h>
#include <algorithm>
#include <cmath>

namespace
{
	Engine::Bounds SelectionBounds(const std::vector<std::shared_ptr<Engine::GameObject>>& selection)
	{
		Engine::Bounds b;
		for (const auto& go : selection)
			if (go) b.Encapsulate(go->GetWorldBounds());
		return b;
	}
}

Engine::SceneCameraController::SceneCameraController()
{
	position.y = 1.5f;
	UpdateTargetFromPosition();
	UpdateOrbitPosition();
}

void Engine::SceneCameraController::Update(const CameraInput& input, float deltaTime)
{
	if (mode2D)
	{
		if (input.pan || input.rotate || input.orbit) Pan2D(input.mouseDelta);
		if (input.wheel != 0.0f) Zoom2D(input.wheel);
		if (input.focus) Focus2D(SelectionManager::Get().GetSelection());
		return;
	}
	else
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

	if (camera.GetProjectionType() == Camera::ProjectionType::Orthographic)
		camera.SetOrthographicSize(distance * tanf(Engine::Mathf::Radians(camera.GetFieldOfView()) * 0.5f));
}

void Engine::SceneCameraController::SetViewportSize(float width, float height)
{
	if (width <= 0.0f || height <= 0.0f)
	{
		LOG_ERROR("Viewport size must be positive.");
		return;
	}

	viewportHeight = height;
	camera.SetAspectRatio(width / height);
}

void Engine::SceneCameraController::FocusOnTarget(const std::vector<std::shared_ptr<GameObject>>& selection)
{
	const Bounds b = SelectionBounds(selection);
	if (!b.valid) return;

	const Vector3 center = b.Center();
	const float radius = std::max(b.Extents().magnitude(), 0.5f);

	const float vFov = Engine::Mathf::Radians(camera.GetFieldOfView());
	const float hFov = 2.0f * atanf(tanf(vFov * 0.5f) * camera.GetAspectRatio());
	const float halfFit = std::min(vFov, hFov) * 0.5f;

	constexpr float padding = 1.2f;
	const float farPos = std::clamp(radius / sinf(halfFit) * padding, minDistance, maxDistance);
	const float nearPos = std::clamp(farPos * 0.5f, minDistance, maxDistance);

	const bool sameTarget = (target - center).LengthSquared() < 1e-6f;
	const bool atFar = fabsf(distance - farPos) < 1e-3f * farPos;
	distance = (sameTarget && atFar) ? nearPos : farPos;

	target = center;
	UpdateOrbitPosition();
}

void Engine::SceneCameraController::LookAround(Vector2 deltaMouse)
{
	ApplyRotation(deltaMouse);
	UpdateTargetFromPosition();
}

void Engine::SceneCameraController::MoveWASD(float dt)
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

	float speed = moveSpeed * (Input::GetKey(SDL_SCANCODE_LSHIFT) ? moveMultiplier : 1.0f);

	position += dir.normalized() * speed * dt;
	UpdateTargetFromPosition();
}

void Engine::SceneCameraController::Rotate(Vector2 delta)
{
	target -= GetRight() * delta.x * 0.03f;
	target -= GetUp() * delta.y * 0.03f;
}

Engine::Matrix4x4 Engine::SceneCameraController::GetViewMatrix() const
{
	if (mode2D) return Matrix4x4::LookAt(Vector3(center2D.x, center2D.y, camera2DZ), Vector3(center2D.x, center2D.y, 0.0f), Vector3::up);
	return Matrix4x4::LookAt(position, target, GetUp());
}

Engine::Vector3 Engine::SceneCameraController::GetPosition() const
{
	return mode2D ? Vector3(center2D.x, center2D.y, camera2DZ) : position;
}

void Engine::SceneCameraController::Set2D(bool enabled)
{
	if (mode2D == enabled) return;
	mode2D = enabled;

	if (enabled)
	{
		center2D = Vector2(target.x, target.y);
		size2D = distance * tanf(Engine::Mathf::Radians(camera.GetFieldOfView()) * 0.5f);

		previousProjection = camera.GetProjectionType();
		camera.SetProjectionType(Camera::ProjectionType::Orthographic);
		camera.SetOrthographicSize(size2D);

		float farPlane = std::clamp(2000.0f * size2D, 1000.0f, maxCameraFarPlane);
		float nearPlane = -farPlane;

		camera.SetClipPlanes(nearPlane, farPlane, false);
	}
	else
	{
		camera.SetProjectionType(previousProjection);
		camera.SetClipPlanes(nearP, farP, false);
		target.x = center2D.x;
		target.y = center2D.y;
		distance = size2D / tanf(Engine::Mathf::Radians(camera.GetFieldOfView()) * 0.5f);
		UpdateOrbitPosition();
	}
}

void Engine::SceneCameraController::Orbit(Vector2 delta)
{
	ApplyRotation(delta);
	UpdateOrbitPosition();
}

void Engine::SceneCameraController::Pan(Vector2 delta)
{
	Vector3 right	= GetRight();
	Vector3 up	= GetUp();

	const float speed = panSpeed * distance; // Pan speed scales with distance to target

	target += right * delta.x * speed;
	target += up * delta.y * speed;

	UpdateOrbitPosition();
}

void Engine::SceneCameraController::Zoom(float deltaZoom)
{
	distance *= (1.0f + zoomSpeed * deltaZoom); // Zoom speed scales with distance to target

	UpdateOrbitPosition();
}

void Engine::SceneCameraController::Pan2D(Vector2 delta)
{
	const float wp = GetWorldByPixel();
	center2D.x += delta.x * wp;
	center2D.y += delta.y * wp;
}

void Engine::SceneCameraController::Zoom2D(float wheel)
{
	size2D *= (1.0f + zoomSpeed * wheel);
	size2D = Engine::Mathf::Clamp(size2D, 0.05f, 100000.0f);
	camera.SetOrthographicSize(size2D);
}

void Engine::SceneCameraController::Focus2D(const std::vector<std::shared_ptr<GameObject>>& selection)
{
	const Bounds b = SelectionBounds(selection);
	if (!b.valid) return;

	const Vector3 c = b.Center();
	const Vector3 e = b.Extents();
	center2D = Vector2(c.x, c.y);

	const float needed = std::max(e.y, e.x / camera.GetAspectRatio());
	size2D = Engine::Mathf::Clamp(std::max(needed, 0.5f) * 1.2f, 0.05f, 100000.0f);
	camera.SetOrthographicSize(size2D);
}

void Engine::SceneCameraController::UpdateOrbitPosition()
{
	position = target - GetForward() * distance;
}

void Engine::SceneCameraController::ApplyRotation(Vector2 delta)
{
	const float yawAmount = -delta.x * mouseSensitivity;
	const float pitchAmount = delta.y * mouseSensitivity;

	orientation = Quaternion::AngleAxis(yawAmount, Vector3::up) * orientation; // Yaw
	orientation = orientation * Quaternion::AngleAxis(pitchAmount, Vector3::right); // Pitch
	orientation = orientation.normalized();
}

void Engine::SceneCameraController::UpdateTargetFromPosition()
{
	target = position + GetForward() * distance;
}