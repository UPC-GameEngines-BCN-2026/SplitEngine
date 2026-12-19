#include "Quaternion.h"
#include "Mathf.h"

namespace Engine
{
    const Quaternion Quaternion::identity(0.0f, 0.0f, 0.0f, 1.0f);

    Quaternion Quaternion::AngleAxis(float degrees, const Vector3& axis)
    {
        Vector3 a = axis.normalized();
        float half = Mathf::Radians(degrees) * 0.5f;
        float s = std::sin(half);
        return Quaternion(a.x * s, a.y * s, a.z * s, std::cos(half));
    }
    Quaternion Quaternion::Euler(float x, float y, float z)
    {
        return AngleAxis(y, Vector3::up)
            * AngleAxis(x, Vector3::right)
            * AngleAxis(z, Vector3::forward);
    }

    Quaternion Quaternion::operator*(const Quaternion& q) const
    {
        return Quaternion(
            w * q.x + x * q.w + y * q.z - z * q.y,
            w * q.y - x * q.z + y * q.w + z * q.x,
            w * q.z + x * q.y - y * q.x + z * q.w,
            w * q.w - x * q.x - y * q.y - z * q.z);
    }

    Vector3 Quaternion::operator*(const Vector3& v) const
    {
        Vector3 u(x, y, z);
        Vector3 t = Vector3::Cross(u, v) * 2.0f;
        return v + t * w + Vector3::Cross(u, t);
    }

    float Quaternion::Dot(const Quaternion& a, const Quaternion& b)
    {
        return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    }

    Quaternion Quaternion::normalized() const
    {
        float len = std::sqrt(Dot(*this, *this));
        if (len <= 0.0f) return identity;
        return Quaternion(x / len, y / len, z / len, w / len);
    }

    Quaternion Quaternion::inverse() const
    {
        return Quaternion(-x, -y, -z, w);
    }

    Quaternion Quaternion::Slerp(Quaternion a, Quaternion b, float t)
    {
        t = Mathf::Clamp01(t);
        float d = Dot(a, b);

        if (d < 0.0f) { b = Quaternion(-b.x, -b.y, -b.z, -b.w); d = -d; }
        if (d > 0.9995f) { return Quaternion(a.x + t * (b.x - a.x), a.y + t * (b.y - a.y), a.z + t * (b.z - a.z), a.w + t * (b.w - a.w)).normalized(); }

        float theta = std::acos(d);
        float sinTheta = std::sin(theta);
        float sa = std::sin((1.0f - t) * theta) / sinTheta;
        float sb = std::sin(t * theta) / sinTheta;
        return Quaternion(a.x * sa + b.x * sb, a.y * sa + b.y * sb, a.z * sa + b.z * sb, a.w * sa + b.w * sb);
    }

    Quaternion Quaternion::LookRotation(const Vector3& forward, const Vector3& up)
    {
        // Forward
        Vector3 f = forward.normalized();
        if (f == Vector3::zero) return identity;

        // Right
        Vector3 r = Vector3::Cross(up, f).normalized();
        if (r == Vector3::zero) { r = Vector3::Cross(Vector3::right, f).normalized(); }

        // Up
        Vector3 u = Vector3::Cross(f, r);

        // Rotation matrix with columns r, u, f -> quaternion
        float m00 = r.x, m01 = u.x, m02 = f.x;
        float m10 = r.y, m11 = u.y, m12 = f.y;
        float m20 = r.z, m21 = u.z, m22 = f.z;

        float trace = m00 + m11 + m22;
        Quaternion q;
        if (trace > 0.0f)
        {
            float s = std::sqrt(trace + 1.0f) * 2.0f;
            q = Quaternion((m21 - m12) / s, (m02 - m20) / s, (m10 - m01) / s, 0.25f * s);
        }

        else if (m00 > m11 && m00 > m22)
        {
            float s = std::sqrt(1.0f + m00 - m11 - m22) * 2.0f;
            q = Quaternion(0.25f * s, (m01 + m10) / s, (m02 + m20) / s, (m21 - m12) / s);
        }

        else if (m11 > m22)
        {
            float s = std::sqrt(1.0f + m11 - m00 - m22) * 2.0f;
            q = Quaternion((m01 + m10) / s, 0.25f * s, (m12 + m21) / s, (m02 - m20) / s);
        }

        else
        {
            float s = std::sqrt(1.0f + m22 - m00 - m11) * 2.0f;
            q = Quaternion((m02 + m20) / s, (m12 + m21) / s, 0.25f * s, (m10 - m01) / s);
        }
        return q.normalized();
    }

    Quaternion Quaternion::FromAxes(const Vector3& r, const Vector3& u, const Vector3& f)
    {
        float m00 = r.x, m01 = u.x, m02 = f.x;
        float m10 = r.y, m11 = u.y, m12 = f.y;
        float m20 = r.z, m21 = u.z, m22 = f.z;

        float trace = m00 + m11 + m22;
        Quaternion q;
        if (trace > 0.0f) {
            float s = std::sqrt(trace + 1.0f) * 2.0f;
            q = Quaternion((m21 - m12) / s, (m02 - m20) / s, (m10 - m01) / s, 0.25f * s);
        }
        else if (m00 > m11 && m00 > m22) {
            float s = std::sqrt(1.0f + m00 - m11 - m22) * 2.0f;
            q = Quaternion(0.25f * s, (m01 + m10) / s, (m02 + m20) / s, (m21 - m12) / s);
        }
        else if (m11 > m22) {
            float s = std::sqrt(1.0f + m11 - m00 - m22) * 2.0f;
            q = Quaternion((m01 + m10) / s, 0.25f * s, (m12 + m21) / s, (m02 - m20) / s);
        }
        else {
            float s = std::sqrt(1.0f + m22 - m00 - m11) * 2.0f;
            q = Quaternion((m02 + m20) / s, (m12 + m21) / s, 0.25f * s, (m10 - m01) / s);
        }
        return q.normalized();
    }

    Vector3 Quaternion::EulerAngles() const
    {
        float sinX = 2.0f * (w * x - y * z);
        float ex = (std::abs(sinX) >= 1.0f) ? std::copysign(Mathf::PI * 0.5f, sinX) : std::asin(sinX);
        float ey = std::atan2(2.0f * (w * y + x * z), 1.0f - 2.0f * (x * x + y * y));
        float ez = std::atan2(2.0f * (w * z + x * y), 1.0f - 2.0f * (x * x + z * z));
        return Vector3(Mathf::Degrees(ex), Mathf::Degrees(ey), Mathf::Degrees(ez));
    }
}