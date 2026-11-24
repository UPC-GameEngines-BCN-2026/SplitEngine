#pragma once
#include "Camera.h"

#include <Math/Vector3.h>
#include <Math/Quaternion.h>
#include "Math/Matrix4x4.h"
#include "Utility/SelectionManager.h"
#include "GameObject/GameObject.h"

struct CameraInput
{
	Vector2 mouseDelta{ 0.0f, 0.0f };
	float wheel = 0.0f;
	bool orbit = false;
	bool pan = false;
	bool rotate = false;
	bool focus = false;
};

class SceneCameraController
{
public:
	SceneCameraController();

	void Update(const CameraInput& input, float deltaTime);
	void SetViewportSize(float width, float height); // Updates aspect ratio of the camera based on the viewport size

	void FocusOnTarget(std::vector<std::shared_ptr<GameObject>> selection); // Focuses the camera on the target point (For the future, key F will be used)
	void LookAround(Vector2 deltaMouse);
	void MoveWASD(float dt);
	void Rotate(Vector2 delta = Vector2::zero);

	Camera& GetCamera() { return camera; }
	const Camera& GetCamera() const { return camera; }

	Matrix4x4 GetViewMatrix() const;
	Matrix4x4 GetProjectionMatrix() const { return camera.GetProjectionMatrix(); }

	Vector3 GetPosition() const;

	// Used to get the camera's forward, right, and up vectors based on its orientation
	Vector3 GetForward() const	{ return orientation * Vector3::forward; }
	Vector3 GetRight() const	{ return orientation * Vector3::right; }
	Vector3 GetUp() const		{ return orientation * Vector3::up; }

	void Set2D(bool enabled);
	bool Is2D() const { return mode2D; }
	float GetWorldByPixel() const { return 2.0f * camera.GetOrthographicSize() / viewportHeight; }

private:
	void Orbit(Vector2 delta = Vector2::zero);
	void Pan(Vector2 delta = Vector2::zero);
	void Zoom(float deltaZoom);

	void Pan2D(Vector2 delta = Vector2::zero);
	void Zoom2D(float wheel);
	void Focus2D(const std::vector<std::shared_ptr<GameObject>>& selection);

	void UpdateOrbitPosition();	// Updates the camera's position based on the current yaw, pitch, and distance from the target point
	void ApplyRotation(Vector2 delta);
	void UpdateTargetFromPosition();

private:
	Camera camera;

	Vector3 position = Vector3(0.0f, 0.0f, -5.0f); // Camera position in world space
	Vector3 target	 = Vector3(0.0f, 0.0f, 0.0f);	// Point the camera is looking at
	Vector3 up		 = Vector3(0.0f, 1.0f, 0.0f);	// Up direction for the camera

	Quaternion orientation = Quaternion::identity; // Camera orientation as a quaternion (sustitutes yaw and pitch so there are no limits while rotating)

	float distance	= 5.0f;		// Distance from the camera to the target point

	float mouseSensitivity	= 0.2f;	// Sensitivity of mouse movement for camera rotation
	float panSpeed	= 0.002f;		// Speed at which the camera pans
	float zoomSpeed = -0.1f;		// Speed at which the camera zooms

	float minDistance = 0.5f;	// Minimum distance from the camera to the target point
	float maxDistance = 100000000.0f;	// Maximum distance from the camera to the target point

	float nearZoomDistance = 7.0f;
	float farZoomDistance = 13.5f;

	float moveSpeed = 7.0f;
	float moveMultiplier = 4.0f;

	const float maxCameraFarPlane = 1e+9f;

	float nearP = 0.3f;
	float farP = 1000.0f;

	bool mode2D = false;
	Vector2 center2D = { 0.0f, 0.0f };
	float size2D = 5.0f;
	float viewportHeight = 1080.0f;
	Camera::ProjectionType previousProjection = Camera::ProjectionType::Perspective;
	static constexpr float camera2DZ = -500.0f;
};