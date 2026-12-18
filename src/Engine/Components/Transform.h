#pragma once
#include <Math/Vector3.h>
#include <Math/Quaternion.h>
#include <Math/Matrix4x4.h>

#include "Component/Component.h"
#include <Utility/Json.h>

namespace Engine
{
	class Transform : public Component
	{
	public:
		Transform() { typeId = GetTypeId<Transform>(); }

		void DrawInspectorFields() override;

		bool CanBeRemoved() const override { return false; }
		bool CanBeDisabled() const override { return false; }

		Matrix4x4 GetLocalMatrix() const;	// Matrix relative to the parent
		Matrix4x4 GetWorldMatrix() const;	// Matrix in world space
		void SetLocalMatrix(const Matrix4x4& matrix);
		void SetWorldMatrix(const Matrix4x4& world);

		// Rotation as quaternion
		Quaternion GetLocalRotation() const;
		void SetLocalRotation(const Quaternion& q);

		// World
		Vector3 GetWorldPosition() const;
		void SetWorldPosition(const Vector3 p);
		Quaternion GetWorldRotation() const;
		void SetWorldRotation(const Quaternion& q);
		Vector3 GetWorldScale() const;
		void SetWorldScale(const Vector3 s);

		Vector3 Forward() const;
		Vector3 Right() const;
		Vector3 Up() const;

		// Helpers
		void Translate(const Vector3& delta);						// Local space
		void Rotate(const Vector3& axis, float degrees);			// Local space
		void LookAt(const Vector3& worldTarget, const Vector3& up = Vector3::up);

	public:
		const Transform* parent = nullptr;	// If null it does not have a parent, and is in world space

		Vector3 localPosition = { 0.0f,0.0f,0.0f };
		Vector3 localRotation = { 0.0f,0.0f,0.0f };
		Vector3 localScale = { 1.0f,1.0f,1.0f };

	};

	inline void to_json(json& j, const Transform& transform)
	{
		j = json{ {"position", transform.localPosition}, {"rotation", transform.localRotation}, {"scale", transform.localScale} };
	}

	inline void from_json(const json& j, Transform& transform)
	{
		transform.localPosition = j["position"];
		transform.localRotation = j["rotation"];
		transform.localScale = j["scale"];
	}
}