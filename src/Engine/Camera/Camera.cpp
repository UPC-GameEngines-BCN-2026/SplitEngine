#include "Camera.h"
#include "PrintLog/Log.h"

#include <Math/Mathf.h>

namespace Engine
{
	void Camera::SetProjectionType(ProjectionType type)
	{
		projectionType = type;
		projectionDirty = true;
	}

	void Camera::SetFieldOfView(float fov)
	{
		fieldOfView = Mathf::Clamp(fov, 1.0f, 179.0f); // Clamp to avoid extreme FOV values
		projectionDirty = true;
	}

	void Camera::SetClipPlanes(float nPlane, float fPlane, bool nPlanePositive)
	{
		if (nPlanePositive)
		{
			nearPlane = std::max(nPlane, 0.01f);
			farPlane = std::max(fPlane, nearPlane + 0.01f);
		}
		else
		{
			nearPlane = nPlane;
			farPlane = fPlane;
		}
		projectionDirty = true;
	}

	void Camera::SetOrthographicSize(float halfHeight)
	{
		orthographicSize = std::max(halfHeight, 0.01f); // Ensure orthographic size is positive
		projectionDirty = true;
	}

	void Camera::SetAspectRatio(float aspect)
	{
		if (aspect <= 0.0f)
		{
			LOG_ERROR("Aspect ratio must be positive.");
			return;
		}

		aspectRatio = aspect;
		projectionDirty = true;
	}

	const Matrix4x4 Camera::GetProjectionMatrix() const
	{
		if (projectionDirty)
		{
			RebuildProjection();
			projectionDirty = false;
		}
		return projectionMatrix;
	}

	Matrix4x4 Camera::ViewFromTransform(const Matrix4x4 transform) { return transform.Inverse(); }

	void Camera::RebuildProjection() const
	{
		if (projectionType == ProjectionType::Perspective)
		{
			projectionMatrix = Matrix4x4::Perspective(fieldOfView, aspectRatio, nearPlane, farPlane);
		}
		else
		{
			const float halfWidth = orthographicSize * aspectRatio;
			projectionMatrix = Matrix4x4::Ortho(-halfWidth, halfWidth, -orthographicSize, orthographicSize, nearPlane, farPlane);
		}
	}
}