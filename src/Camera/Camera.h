#pragma once
#include <glm/glm.hpp>

// In a future will be the base form the Camera GameObject
class Camera
{
public:
	enum class ProjectionType
	{
		Perspective,
		Orthographic
	};

	void SetProjectionType(ProjectionType type);
	void SetFieldOfView(float fov);
	void SetClipPlanes(float nearPlane, float farPlane);
	void SetOrthographicSize(float halfHeight);
	void SetAspectRatio(float aspect);

	ProjectionType GetProjectionType() const	{ return projectionType; }
	float getFieldOfView() const				{ return fieldOfView; }
	float GetNearPlane() const					{ return nearPlane; }
	float GetFarPlane() const					{ return farPlane; }
	float GetOrthographicSize() const			{ return orthographicSize; }
	float GetAspectRatio() const				{ return aspectRatio; }

	const glm::mat4& GetProjectionMatrix() const; // Returns the projection matrix and rebuilds it if necessary

	// Returns the view matrix from a given transform matrix, used to positioning & orientate the camera 
	static glm::mat4 ViewFromTransform(const glm::mat4& transform); // Will be used when the camera GameObject is created

private:
	void RebuildProjection() const;

private:
	ProjectionType projectionType = ProjectionType::Perspective;

	float fieldOfView = 60.0f;	// In degrees

	// All outside this values are not drawn
	float nearPlane = 0.1f;		// Distance to the near clipping plane
	float farPlane = 1000.0f;	// Distance to the far clipping plane

	float orthographicSize = 5.0f; // Half-height for orthographic projection
	float aspectRatio = 1.0f;

	// This two variables are mutable because GetProjectionMatrix (especially) is const
	mutable glm::mat4 projectionMatrix = glm::mat4(1.0f);	// Projection matrix, to transform 3D objects to a 2D image (screen)
	mutable bool projectionDirty = true;	// Flag to indicate if the projection matrix needs to be rebuilt
};