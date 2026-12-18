#include "Transform.h"
#include <Math/Quaternion.h>
#include <Math/Matrix4x4.h>
#include <imgui.h>
#include "Component/ComponentRegistry.h"
#include "../Editor/Widgets/ObjectSelector.h"

namespace Engine
{
    REGISTER_COMPONENT(Transform);

    void Transform::DrawInspectorFields()
    {
        if (ImGui::DragFloat3("Position", &localPosition.x, 0.05f))
            if (!gameObject.expired())gameObject.lock()->RefreshBounds();

        if (ImGui::DragFloat3("Rotation", &localRotation.x, 0.5f))
            if (!gameObject.expired())gameObject.lock()->RefreshBounds();

        if (ImGui::DragFloat3("Scale", &localScale.x, 0.01f))
            if (!gameObject.expired())gameObject.lock()->RefreshBounds();
    }

    Quaternion Transform::GetLocalRotation() const
    {
        return Quaternion::Euler(localRotation);
    }

    void Transform::SetLocalRotation(const Quaternion& q)
    {
        localRotation = q.normalized().EulerAngles();
    }

    Matrix4x4 Transform::GetLocalMatrix() const
    {
        return Matrix4x4::TRS(localPosition, GetLocalRotation(), localScale);
    }

    Matrix4x4 Transform::GetWorldMatrix() const
    {
        Matrix4x4 local = GetLocalMatrix();
        return parent ? parent->GetWorldMatrix() * local : local;
    }

    void Transform::SetLocalMatrix(const Matrix4x4& matrix)
    {
        Vector3 position, scale;
        Quaternion rotation;

        matrix.Decompose(position, rotation, scale);

        localPosition = position;
        localScale = scale;
        SetLocalRotation(rotation);
    }

    void Transform::SetWorldMatrix(const Matrix4x4& world)
    {
        Matrix4x4 local = parent ? parent->GetWorldMatrix().Inverse() * world : world;

        Vector3 p, s;
        Quaternion r;
        local.Decompose(p, r, s);

        localPosition = p;
        localScale = s;
        SetLocalRotation(r);
    }

    Vector3 Transform::GetWorldPosition() const
    {
        return GetWorldMatrix().GetPosition();
    }

    void Transform::SetWorldPosition(const Vector3 p)
    {
        if (!parent)
        {
            localPosition = p;
            return;
        }
        localPosition = parent->GetWorldMatrix().Inverse().MultiplyPoint(p);
    }

    Quaternion Transform::GetWorldRotation() const
    {
        Quaternion local = GetLocalRotation();
        return parent ? parent->GetWorldRotation() * local : local;
    }

    void Transform::SetWorldRotation(const Quaternion& rotation)
    {
        if (!parent)
        {
            SetLocalRotation(rotation);
            return;
        }
        SetLocalRotation(parent->GetWorldRotation().inverse() * rotation);
    }

    Vector3 Transform::GetWorldScale() const
    {
        Matrix4x4 m = GetWorldMatrix();
        return { m.GetColumn3(0).magnitude(), m.GetColumn3(1).magnitude(), m.GetColumn3(2).magnitude() };
    }

    void Transform::SetWorldScale(const Vector3 s)
    {
        if (!parent)
        {
            localScale = s;
            return;
        }
        Vector3 p = parent->GetWorldScale();
        localScale = { p.x != 0 ? s.x / p.x : s.x, p.y != 0 ? s.y / p.y : s.y, p.z != 0 ? s.z / p.z : s.z };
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
        localPosition += GetLocalRotation() * delta;
    }

    void Transform::Rotate(const Vector3& axis, float degrees)
    {
        // Rotation around a local axis
        SetLocalRotation(GetLocalRotation() * Quaternion::AngleAxis(degrees, axis));
    }

    // Ignores the parent's rotation
    void Transform::LookAt(const Vector3& worldTarget, const Vector3& up)
    {
        Vector3 dir = worldTarget - GetWorldPosition();
        if (dir.LengthSquared() <= 0.0f) return;
        SetWorldRotation(Quaternion::LookRotation(dir, up));
    }
}