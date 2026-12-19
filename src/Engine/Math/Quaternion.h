#pragma once
#include "Vector3.h"

namespace Engine
{
    // Similar class of the one in Unity
    class Quaternion
    {
    public:
        float x, y, z, w;

        Quaternion() : x(0), y(0), z(0), w(1) {}
        Quaternion(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}

        static const Quaternion identity;

        static Quaternion AngleAxis(float degrees, const Vector3& axis);
        static Quaternion Euler(float x, float y, float z);
        static Quaternion Euler(const Vector3& degrees) { return Euler(degrees.x, degrees.y, degrees.z); }
        static Quaternion LookRotation(const Vector3& forward, const Vector3& up = Vector3::up);

        // Builds a rotation from three orthonormal axes (the columns of a rotation matrix)
        static Quaternion FromAxes(const Vector3& right, const Vector3& up, const Vector3& forward);
        static Quaternion Slerp(Quaternion a, Quaternion b, float t);
        static float Dot(const Quaternion& a, const Quaternion& b);

        Quaternion normalized() const;
        Quaternion inverse() const;
        Vector3 EulerAngles() const;    // In degrees

        Quaternion operator*(const Quaternion& q) const;
        Vector3 operator*(const Vector3& v) const;
    };
}