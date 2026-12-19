#include "Matrix4x4.h"
#include "Mathf.h"
#include <PrintLog/Log.h>

namespace Engine
{
    Matrix4x4::Matrix4x4()
    {
        for (int c = 0; c < 4; ++c)
            for (int r = 0; r < 4; ++r)
                m[c][r] = (c == r) ? 1.0f : 0.0f;
    }

    const Matrix4x4 Matrix4x4::identity =
    {

    };

    Matrix4x4 Matrix4x4::LookAt(const Vector3& eye, const Vector3& center, const Vector3& up)
    {
        Vector3 f = (center - eye).normalized();
        Vector3 s = Vector3::Cross(f, up).normalized();
        Vector3 u = Vector3::Cross(s, f);

        Matrix4x4 r;
        r.m[0][0] = s.x;  r.m[1][0] = s.y;  r.m[2][0] = s.z;
        r.m[0][1] = u.x;  r.m[1][1] = u.y;  r.m[2][1] = u.z;
        r.m[0][2] = -f.x; r.m[1][2] = -f.y; r.m[2][2] = -f.z;
        r.m[3][0] = -Vector3::Dot(s, eye);
        r.m[3][1] = -Vector3::Dot(u, eye);
        r.m[3][2] = Vector3::Dot(f, eye);
        return r;
    }

    Matrix4x4 Matrix4x4::Perspective(float fovDegrees, float aspect, float zNear, float zFar)
    {
        float t = std::tan(Mathf::Radians(fovDegrees) * 0.5f);

        Matrix4x4 r;
        r.m[0][0] = 1.0f / (aspect * t);
        r.m[1][1] = 1.0f / t;
        r.m[2][2] = -(zFar + zNear) / (zFar - zNear);
        r.m[2][3] = -1.0f;
        r.m[3][2] = -(2.0f * zFar * zNear) / (zFar - zNear);
        r.m[3][3] = 0.0f;
        return r;
    }

    Matrix4x4 Matrix4x4::Ortho(float l, float r_, float b, float t, float n, float f)
    {
        Matrix4x4 r;
        r.m[0][0] = 2.0f / (r_ - l);
        r.m[1][1] = 2.0f / (t - b);
        r.m[2][2] = -2.0f / (f - n);
        r.m[3][0] = -(r_ + l) / (r_ - l);
        r.m[3][1] = -(t + b) / (t - b);
        r.m[3][2] = -(f + n) / (f - n);
        return r;
    }

    Matrix4x4 Matrix4x4::Translate(const Vector3& t)
    {
        Matrix4x4 r;
        r.m[3][0] = t.x; r.m[3][1] = t.y; r.m[3][2] = t.z;
        return r;
    }

    Matrix4x4 Matrix4x4::Scale(const Vector3& s)
    {
        Matrix4x4 r;
        r.m[0][0] = s.x; r.m[1][1] = s.y; r.m[2][2] = s.z;
        return r;
    }

    Matrix4x4 Matrix4x4::Rotate(const Quaternion& q)
    {
        float xx = q.x * q.x, yy = q.y * q.y, zz = q.z * q.z;
        float xy = q.x * q.y, xz = q.x * q.z, yz = q.y * q.z;
        float wx = q.w * q.x, wy = q.w * q.y, wz = q.w * q.z;

        Matrix4x4 r;
        r.m[0][0] = 1.0f - 2.0f * (yy + zz);
        r.m[0][1] = 2.0f * (xy + wz);
        r.m[0][2] = 2.0f * (xz - wy);

        r.m[1][0] = 2.0f * (xy - wz);
        r.m[1][1] = 1.0f - 2.0f * (xx + zz);
        r.m[1][2] = 2.0f * (yz + wx);

        r.m[2][0] = 2.0f * (xz + wy);
        r.m[2][1] = 2.0f * (yz - wx);
        r.m[2][2] = 1.0f - 2.0f * (xx + yy);
        return r;
    }

    Matrix4x4 Matrix4x4::TRS(const Vector3& position, const Quaternion& rotation, const Vector3& scale)
    {
        Matrix4x4 r = Rotate(rotation);
        for (int row = 0; row < 3; ++row) {
            r.m[0][row] *= scale.x;
            r.m[1][row] *= scale.y;
            r.m[2][row] *= scale.z;
        }
        r.m[3][0] = position.x; r.m[3][1] = position.y; r.m[3][2] = position.z;
        return r;
    }

    Matrix4x4 Matrix4x4::operator*(const Matrix4x4& o) const
    {
        Matrix4x4 r;
        for (int c = 0; c < 4; ++c) {
            for (int row = 0; row < 4; ++row) {
                float s = 0.0f;
                for (int k = 0; k < 4; ++k) s += m[k][row] * o.m[c][k];
                r.m[c][row] = s;
            }
        }
        return r;
    }

    Vector3 Matrix4x4::MultiplyPoint(const Vector3& p) const
    {
        return Vector3(
            m[0][0] * p.x + m[1][0] * p.y + m[2][0] * p.z + m[3][0],
            m[0][1] * p.x + m[1][1] * p.y + m[2][1] * p.z + m[3][1],
            m[0][2] * p.x + m[1][2] * p.y + m[2][2] * p.z + m[3][2]);
    }

    Vector3 Matrix4x4::MultiplyVector(const Vector3& v) const
    {
        return Vector3(
            m[0][0] * v.x + m[1][0] * v.y + m[2][0] * v.z,
            m[0][1] * v.x + m[1][1] * v.y + m[2][1] * v.z,
            m[0][2] * v.x + m[1][2] * v.y + m[2][2] * v.z);
    }

    Vector4 Matrix4x4::MultiplyVector4(const Vector4& v) const
    {
        return Vector4(
            m[0][0] * v.x + m[1][0] * v.y + m[2][0] * v.z + m[3][0] * v.w,
            m[0][1] * v.x + m[1][1] * v.y + m[2][1] * v.z + m[3][1] * v.w,
            m[0][2] * v.x + m[1][2] * v.y + m[2][2] * v.z + m[3][2] * v.w,
            m[0][3] * v.x + m[1][3] * v.y + m[2][3] * v.z + m[3][3] * v.w);
    }


    Matrix4x4 Matrix4x4::Inverse() const
    {
        Matrix4x4 result = Matrix4x4::identity;
        Matrix4x4 temp = *this;

        float* a = temp.data();
        float* inv = result.data();

        for (int i = 0; i < 4; ++i)
        {
            int pivot = i;

            for (int row = i + 1; row < 4; ++row)
            {
                if (std::abs(a[row * 4 + i]) > std::abs(a[pivot * 4 + i]))
                    pivot = row;
            }

            if (std::abs(a[pivot * 4 + i]) < 1e-12f)
                return Matrix4x4();

            if (pivot != i)
            {
                for (int col = 0; col < 4; ++col)
                {
                    std::swap(a[i * 4 + col], a[pivot * 4 + col]);
                    std::swap(inv[i * 4 + col], inv[pivot * 4 + col]);
                }
            }

            float divisor = a[i * 4 + i];

            for (int col = 0; col < 4; ++col)
            {
                a[i * 4 + col] /= divisor;
                inv[i * 4 + col] /= divisor;
            }

            for (int row = 0; row < 4; ++row)
            {
                if (row == i) continue;

                float factor = a[row * 4 + i];

                for (int col = 0; col < 4; ++col)
                {
                    a[row * 4 + col] -= factor * a[i * 4 + col];
                    inv[row * 4 + col] -= factor * inv[i * 4 + col];
                }
            }
        }

        return result;
    }

    void Matrix4x4::Decompose(Vector3& position, Quaternion& rotation, Vector3& scale) const
    {
        position = GetPosition();

        Vector3 c0 = GetColumn3(0);
        Vector3 c1 = GetColumn3(1);
        Vector3 c2 = GetColumn3(2);

        scale = Vector3(c0.magnitude(), c1.magnitude(), c2.magnitude());

        // Remove the scale so the axes are pure rotation
        if (scale.x > 0.0f) c0 = c0 / scale.x;
        if (scale.y > 0.0f) c1 = c1 / scale.y;
        if (scale.z > 0.0f) c2 = c2 / scale.z;

        rotation = Quaternion::FromAxes(c0, c1, c2);
    }

    std::ostream& operator<<(std::ostream& os, const Matrix4x4& mat)
    {
        auto m = mat.m;
        os << "" << m[0][0] << ", " << m[0][1] << m[0][2] << ", " << m[0][3] << "\n"
            << "" << m[1][0] << ", " << m[1][1] << m[1][2] << ", " << m[1][3] << "\n"
            << "" << m[2][0] << ", " << m[2][1] << m[2][2] << ", " << m[2][3] << "\n"
            << "" << m[3][0] << ", " << m[3][1] << m[3][2] << ", " << m[3][3];
        return os;
    }
}