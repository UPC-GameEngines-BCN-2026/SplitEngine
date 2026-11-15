#include "Transform.h"
#include <Math/Quaternion.h>
#include <Math/Matrix4x4.h>
#include <imgui.h>
#include "Component/ComponentRegistry.h"
#include "../Editor/Widgets/ObjectSelector.h"

REGISTER_COMPONENT(Transform);

void Transform::DrawInspectorFields()
{
	ImGui::InputFloat3("Position", &position.x);
	ImGui::InputFloat3("Rotation", &rotation.x);
	ImGui::InputFloat3("Scale", &scale.x);
    ObjectSelector<GameObject>::ObjectAction select = [&](std::shared_ptr<GameObject> go) { LOG_ERROR("Object '%s' selected", go->GetName()); this->go = go; };
    ObjectSelector<GameObject>::ObjectAction deselect = [&](std::shared_ptr<GameObject> go) { LOG_ERROR("Object '%s' deselected", go->GetName()); this->go = nullptr; };
    ObjectSelector<GameObject>::Show("Test", select, deselect, go ? go->GetId() : -1);
}

Quaternion Transform::GetRotation() const
{
    return Quaternion::Euler(rotation);
}

void Transform::SetRotation(const Quaternion& q)
{
    rotation = q.normalized().EulerAngles();
}

Matrix4x4 Transform::GetLocalMatrix() const
{
    return Matrix4x4::TRS(position, GetRotation(), scale);
}

Matrix4x4 Transform::GetWorldMatrix() const
{
    Matrix4x4 local = GetLocalMatrix();
    return parent ? parent->GetWorldMatrix() * local : local;
}

Vector3 Transform::GetWorldPosition() const
{
    return GetWorldMatrix().GetPosition();
}

Vector3 Transform::Forward() const
{
    return GetWorldMatrix().GetColumn3(2).normalized();
}

Vector3 Transform::Right() const
{
    return GetWorldMatrix().GetColumn3(0).normalized();
}

Vector3 Transform::Up() const
{
    return GetWorldMatrix().GetColumn3(1).normalized();
}

void Transform::Translate(const Vector3& delta)
{
    position += GetRotation() * delta;
}

void Transform::Rotate(const Vector3& axis, float degrees)
{
    // Rotation around a local axis
    SetRotation(GetRotation() * Quaternion::AngleAxis(degrees, axis));
}

// Ignores the parent's rotation
void Transform::LookAt(const Vector3& worldTarget, const Vector3& up)
{
    Vector3 dir = worldTarget - GetWorldPosition();
    if (dir.LengthSquared() <= 0.0f) return;
    SetRotation(Quaternion::LookRotation(dir, up));
}