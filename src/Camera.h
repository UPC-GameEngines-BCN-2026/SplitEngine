#pragma once
#include <glm/glm.hpp>

class Camera
{
public:
	Camera();

	void Update(float deltaTime);
	void SetViewportSize(float width, float height); // For the future

	glm::mat4 GetViewMatrix() const;
	glm::mat4 GetProjectionMatrix(float aspectRatio) const;

	glm::vec3 GetPosition() const;

private:
	void Orbit(float deltaX, float deltaY);
	void Pan(float deltaX, float deltaY);
	void Zoom(float deltaZoom);

	void UpdateOrbitPosition();	// Updates the camera's position based on the current yaw, pitch, and distance from the target

private:
	glm::vec3 position	= glm::vec3(0.0f, 0.0f, -5.0f); // Camera position in world space
	glm::vec3 target	= glm::vec3(0.0f, 0.0f, 0.0f);	// Point the camera is looking at
	glm::vec3 up		= glm::vec3(0.0f, 1.0f, 0.0f);	// Up direction for the camera

	float yaw		= -90.0f;	// Horizontal rotation angle (in degrees)
	float pitch		= 0.0f;		// Vertical rotation angle (in degrees)
	float distance	= 5.0f;		// Distance from the camera to the target point

	float movementSpeed		= 5.0f;	// Speed at which the camera moves
	float mouseSensitivity	= 0.2f;	// Sensitivity of mouse movement for camera rotation
	float panSpeed	= 0.01f;		// Speed at which the camera pans
	float zoomSpeed = 1.0f;			// Speed at which the camera zooms

	float fieldOfView	= 60;		// Field of view angle (in degrees)
	float nearPlane		= 0.1f;		// Near clipping plane distance
	float farPlane		= 1000.0f;	// Far clipping plane distance

	float viewportWidth		= 1.0f;	// Width of the viewport
	float viewportHeight	= 1.0f;	// Height of the viewport
};