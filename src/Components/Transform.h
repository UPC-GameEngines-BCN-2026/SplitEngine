#pragma once
#include <Math/Vector3.h>
#include <Math/Quaternion.h>
#include <Math/Matrix4x4.h>

#include "Component/Component.h"

class Transform : public Component
{
public:
	Transform() { typeId = GetTypeId<Transform>(); }
	
	Matrix4x4 GetLocalMatrix() const;	// Matrix relative to the parent
	Matrix4x4 GetWorldMatrix() const;	// Matrix in world space

	// Rotation as quaternion
	Quaternion GetRotation() const;
	void SetRotation(const Quaternion& q);

	// World
	Vector3 GetWorldPosition() const;
	Vector3 Forward() const;
	Vector3 Right() const;
	Vector3 Up() const;

	// Helpers
	void Translate(const Vector3& delta);						// Local space
	void Rotate(const Vector3& axis, float degrees);			// Local space
	void LookAt(const Vector3& worldTarget, const Vector3& up = Vector3::up);

	void Init() override {}
	void Start() override {}
	void PreUpdate(float dt) override {}
	void Update(float dt) override {}
	void PostUpdate(float dt) override {}
	void Render(const Matrix4x4& view, const Matrix4x4& projection) override {}
	void Destroy() override {}
	void DrawInspectorFields() override;

public:
	const Transform* parent = nullptr;	// If null it does not have a parent, and is in world space

	Vector3 position	= { 0.0f,0.0f,0.0f };
	Vector3 rotation	= { 0.0f,0.0f,0.0f };
	Vector3 scale		= { 1.0f,1.0f,1.0f };
};
