#pragma once
#include "Math/Matrix4x4.h"

namespace Engine
{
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
		void SetClipPlanes(float nearPlane, float farPlane, bool nPlanePositive = true); // In 3D Near Plane has to be always positive, in 2D nope
		void SetOrthographicSize(float halfHeight);
		void SetAspectRatio(float aspect);

		ProjectionType GetProjectionType() const { return projectionType; }
		float GetFieldOfView() const { return fieldOfView; }
		float GetNearPlane() const { return nearPlane; }
		float GetFarPlane() const { return farPlane; }
		float GetOrthographicSize() const { return orthographicSize; }
		float GetAspectRatio() const { return aspectRatio; }

		const Matrix4x4 GetProjectionMatrix() const; // Returns the projection matrix and rebuilds it if necessary

		// Returns the view matrix from a given transform matrix, used to positioning & orientate the camera 
		static Matrix4x4 ViewFromTransform(const Matrix4x4 transform); // Will be used when the camera GameObject is created

	private:
		void RebuildProjection() const;

	private:
		ProjectionType projectionType = ProjectionType::Perspective;

		float fieldOfView = 60.0f;	// In degrees

		// All outside this values are not drawn
		float nearPlane = 0.3f;		// Distance to the near clipping plane
		float farPlane = 1000.0f;	// Distance to the far clipping plane

		float orthographicSize = 5.0f; // Half-height for orthographic projection
		float aspectRatio = 1.0f;

		// This two variables are mutable because GetProjectionMatrix (especially) is const
		mutable Matrix4x4 projectionMatrix = Matrix4x4::identity;	// Projection matrix, to transform 3D objects to a 2D image (screen)
		mutable bool projectionDirty = true;	// Flag to indicate if the projection matrix needs to be rebuilt
	};
}