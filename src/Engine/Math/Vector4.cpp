#include "Vector4.h"
#include "Mathf.h"
#include <PrintLog/Log.h>

namespace Engine
{
    // Constructors
    Vector4::Vector4() : x(0), y(0), z(0), w(0) {}
    Vector4::Vector4(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}
    Vector4::Vector4(const Vector3& xyz, float w) : x(xyz.x), y(xyz.y), z(xyz.z), w(w) {}

    const Vector4 Vector4::zero(0.0f, 0.0f, 0.0f, 0.0f);
    const Vector4 Vector4::one(1.0f, 1.0f, 1.0f, 1.0f);

    float Vector4::Distance(const Vector4& a, const Vector4& b)
    {
        return (b - a).magnitude();
    }

    float Vector4::Dot(const Vector4& a, const Vector4& b)
    {
        return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    }

    float Vector4::Lerp(float a, float b, float i)
    {
        if (i > 1.0f || i < 0.0f) LOG_WARNING("Interpolation value is not allowed");
        return a + i * (b - a);
    }

    Vector4 Vector4::Lerp(const Vector4& a, const Vector4& b, float t)
    {
        t = Mathf::Clamp01(t);
        return a + (b - a) * t;
    }

    // Vector operations
    float Vector4::magnitude() const {
        return std::sqrt(LengthSquared());
    }

    float Vector4::LengthSquared() const {
        return x * x + y * y + z * z + w * w;
    }

    Vector4 Vector4::normalized() const {
        float length = magnitude();
        if (length > 0.0f) return *this / length;

        return Vector4::zero;
    }

    // Sum
    Vector4 Vector4::operator+(const Vector2& other) const { return Vector4(x + other.x, y + other.y, z, w); }
    Vector4 Vector4::operator+(const Vector3& other) const { return Vector4(x + other.x, y + other.y, z + other.z, w); }
    Vector4 Vector4::operator+(const Vector4& other) const { return Vector4(x + other.x, y + other.y, z + other.z, w + other.w); }

    // Subtraction
    Vector4 Vector4::operator-(const Vector2& other) const { return Vector4(x - other.x, y - other.y, z, w); }
    Vector4 Vector4::operator-(const Vector3& other) const { return Vector4(x - other.x, y - other.y, z - other.z, w); }
    Vector4 Vector4::operator-(const Vector4& other) const { return Vector4(x - other.x, y - other.y, z - other.z, w - other.w); }
    Vector4 Vector4::operator-() const { return Vector4(-x, -y, -z, -w); }

    // Scalar multiplication and division
    Vector4 Vector4::operator*(float scalar) const { return Vector4(x * scalar, y * scalar, z * scalar, w * scalar); }
    Vector4 Vector4::operator/(float scalar) const { return Vector4(x / scalar, y / scalar, z / scalar, w / scalar); }

    Vector4& Vector4::operator+=(const Vector4& other) { x += other.x; y += other.y; z += other.z; w += other.w; return *this; }
    Vector4& Vector4::operator-=(const Vector4& other) { x -= other.x; y -= other.y; z -= other.z; w -= other.w; return *this; }
    Vector4& Vector4::operator*=(const Vector4& other) { x *= other.x; y *= other.y; z *= other.z; w *= other.w; return *this; }
    Vector4& Vector4::operator+=(float scalar) { x += scalar; y += scalar; z += scalar; w += scalar; return *this; }
    Vector4& Vector4::operator-=(float scalar) { x -= scalar; y -= scalar; z -= scalar; w -= scalar; return *this; }
    Vector4& Vector4::operator*=(float scalar) { x *= scalar; y *= scalar; z *= scalar; w *= scalar; return *this; }
    Vector4& Vector4::operator/=(float scalar) { x /= scalar; y /= scalar; z /= scalar; w /= scalar; return *this; }

    Vector4 operator*(float scalar, const Vector4& v) { return v * scalar; }

    // Output stream operator
    std::ostream& operator<<(std::ostream& os, const Vector4& vec) {
        os << "(" << vec.x << ", " << vec.y << ", " << vec.z << ", " << vec.w << ")";
        return os;
    }

    bool Vector4::operator==(const Vector4& other) const {
        return x == other.x && y == other.y && z == other.z && w == other.w;
    }

    bool Vector4::operator!=(const Vector4& other) const {
        return x != other.x || y != other.y || z != other.z || w != other.w;
    }

    bool Vector4::operator<(const Vector4& other) const {
        if (x != other.x) return x < other.x;
        if (y != other.y) return y < other.y;
        if (z != other.z) return z < other.z;
        return w < other.w;
    }

    // L13 TODO 1: Implement Distance between two vectors (Manahttan, Euclidean, Squared)
    float Vector4::distanceMahattan(const Vector4& other) const {
        return std::abs(x - other.x) + std::abs(y - other.y) + std::abs(z - other.z) + std::abs(w - other.w);
    }

    float Vector4::distanceEuclidean(const Vector4& other) const {
        return std::sqrt(distanceSquared(other));
    }

    float Vector4::distanceSquared(const Vector4& other) const {
        float dx = x - other.x;
        float dy = y - other.y;
        float dz = z - other.z;
        float dw = w - other.w;
        return dx * dx + dy * dy + dz * dz + dw * dw;
    }
}