#pragma once
#include "Vector3.h"
#include "Vector4.h"
#include "Quaternion.h"

class Matrix4x4
{
public:
    float m[4][4];

    Matrix4x4();    // Identity

    static const Matrix4x4 identity;

    static Matrix4x4 LookAt(const Vector3& eye, const Vector3& center, const Vector3& up);
    static Matrix4x4 Perspective(float fovDegrees, float aspect, float zNear, float zFar);
    static Matrix4x4 Ortho(float left, float right, float bottom, float top, float zNear, float zFar);
    static Matrix4x4 Translate(const Vector3& t);
    static Matrix4x4 Scale(const Vector3& s);
    static Matrix4x4 Rotate(const Quaternion& q);
    static Matrix4x4 TRS(const Vector3& position, const Quaternion& rotation, const Vector3& scale);

    Matrix4x4 operator*(const Matrix4x4& other) const;
    Matrix4x4 Inverse() const;

    // Splits a TRS matrix into position, rotation and scale
    void Decompose(Vector3& position, Quaternion& rotation, Vector3& scale) const;  // Inverse of TRS

    Vector3 MultiplyPoint(const Vector3& p) const;
    Vector3 MultiplyVector(const Vector3& v) const;
    Vector4 MultiplyVector4(const Vector4& v) const;

    Vector3 GetPosition() const { return Vector3(m[3][0], m[3][1], m[3][2]); }
    Vector3 GetDirection() const { return Vector3(m[0][2], m[1][2], m[2][2]); }
    Vector3 GetColumn3(int c) const { return Vector3(m[c][0], m[c][1], m[c][2]); }
    Vector4 GetRow4(int c) const { return Vector4(m[0][c], m[1][c], m[2][c], m[3][c]); }

    float* data() { return &m[0][0]; }
    const float* data() const { return &m[0][0]; }

    // Output stream operator
    friend std::ostream& operator<<(std::ostream& os, const Matrix4x4& vec);
};