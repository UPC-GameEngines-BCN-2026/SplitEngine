#pragma once
#include "Camera.h"

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

struct CameraInput
{
	glm::vec2 mouseDelta{ 0.0f, 0.0f };
	float wheel = 0.0f;
	bool orbit = false;
	bool pan = false;
};

class SceneCameraController
{
public:
	SceneCameraController();

	void Update(const CameraInput& input,float deltaTime);
	void SetViewportSize(float width, float height); // Updates aspect ratio of the camera based on the viewport size

	void FocusOnTarget(const glm::vec3& point, float distance); // Focuses the camera on the target point (For the future, key F will be used)

	Camera& GetCamera() { return camera; }
	const Camera& GetCamera() const { return camera; }

	glm::mat4 GetViewMatrix() const;	// Returns the view matrix based on the camera's position and orientation
	const glm::mat4 GetProjectionMatrix() const { return camera.GetProjectionMatrix(); }	// Returns the projection matrix from the camera

	glm::vec3 GetPosition() const { return position; }

	// Used to get the camera's forward, right, and up vectors based on its orientation
	glm::vec3 GetForward() const	{ return orientation * glm::vec3(0.0f, 0.0f, 1.0f); }
	glm::vec3 GetRight() const		{ return orientation * glm::vec3(1.0f, 0.0f, 0.0f); }
	glm::vec3 GetUp() const			{ return orientation * glm::vec3(0.0f, 1.0f, 0.0f); }

private:
	void Orbit(float deltaX, float deltaY);
	void Pan(float deltaX, float deltaY);
	void Zoom(float deltaZoom);

	void UpdateOrbitPosition();	// Updates the camera's position based on the current yaw, pitch, and distance from the target point

private:
	Camera camera;

	glm::vec3 position	= glm::vec3(0.0f, 0.0f, -5.0f); // Camera position in world space
	glm::vec3 target	= glm::vec3(0.0f, 0.0f, 0.0f);	// Point the camera is looking at
	glm::vec3 up		= glm::vec3(0.0f, 1.0f, 0.0f);	// Up direction for the camera

	glm::quat orientation{ 1.0f, 0.0f, 0.0f, 0.0f }; // Camera orientation as a quaternion (sustitutes yaw and pitch so there are no limits while rotating)

	float distance	= 5.0f;		// Distance from the camera to the target point

	float mouseSensitivity	= 0.2f;	// Sensitivity of mouse movement for camera rotation
	float panSpeed	= 0.002f;		// Speed at which the camera pans
	float zoomSpeed = -0.1f;		// Speed at which the camera zooms

	float minDistance = 0.5f;	// Minimum distance from the camera to the target point
	float maxDistance = 100.0f;	// Maximum distance from the camera to the target point
};