#include "Vector3.h"
#include "Mathf.h"
#include <PrintLog/Log.h>

namespace Engine
{
    // Constructors
    Vector3::Vector3() : x(0), y(0), z(0) {}
    Vector3::Vector3(float x, float y, float z) : x(x), y(y), z(z) {}
    Vector3::Vector3(const Vector2& xy, float z) : x(xy.x), y(xy.y), z(z) {}

    const Vector3 Vector3::zero(0.0f, 0.0f, 0.0f);
    const Vector3 Vector3::one(1.0f, 1.0f, 1.0f);

    const Vector3 Vector3::right(1.0f, 0.0f, 0.0f);
    const Vector3 Vector3::left(-1.0f, 0.0f, 0.0f);
    const Vector3 Vector3::up(0.0f, 1.0f, 0.0f);
    const Vector3 Vector3::down(0.0f, -1.0f, 0.0f);

    const Vector3 Vector3::forward(0.0f, 0.0f, 1.0f);
    const Vector3 Vector3::back(0.0f, 0.0f, -1.0f);

    float Vector3::Distance(const Vector3& a, const Vector3& b)
    {
        return (b - a).magnitude();
    }

    float Vector3::Dot(const Vector3& a, const Vector3& b)
    {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    }

    Vector3 Vector3::Cross(const Vector3& a, const Vector3& b)
    {
        return Vector3(a.y * b.z - a.z * b.y,
            a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x);
    }

    float Vector3::Lerp(float a, float b, float i)
    {
        if (i > 1.0f || i < 0.0f) LOG_WARNING("Interpolation value is not allowed");
        return a + i * (b - a);
    }

    Vector3 Vector3::Lerp(const Vector3& a, const Vector3& b, float t)
    {
        t = Mathf::Clamp01(t);
        return a + (b - a) * t;
    }

    // Vector operations
    // Use when the real distance is needed, otherwise use LengthSquared for performance
    float Vector3::magnitude() const {
        return std::sqrt(LengthSquared());
    }

    // To compare distances
    float Vector3::LengthSquared() const {
        return x * x + y * y + z * z;
    }

    Vector3 Vector3::normalized() const {
        float length = magnitude();
        if (length > 0.0f) return *this / length;

        return Vector3::zero;
    }

    Vector3 Vector3::operator+(const Vector3& other) const { return Vector3(x + other.x, y + other.y, z + other.z); }
    Vector3 Vector3::operator+(const Vector2& other) const { return Vector3(x + other.x, y + other.y, z); }
    Vector3 Vector3::operator-(const Vector3& other) const { return Vector3(x - other.x, y - other.y, z - other.z); }
    Vector3 Vector3::operator-(const Vector2& other) const { return Vector3(x - other.x, y - other.y, z); }
    Vector3 Vector3::operator/(const Vector3& other) const { return Vector3(x / other.x, y / other.y, z / other.z); }
    Vector3 Vector3::operator-() const { return Vector3(-x, -y, -z); }
    Vector3 Vector3::operator*(float scalar) const { return Vector3(x * scalar, y * scalar, z * scalar); }
    Vector3 Vector3::operator/(float scalar) const { return Vector3(x / scalar, y / scalar, z / scalar); }

    Vector3& Vector3::operator+=(const Vector3& other) { x += other.x; y += other.y; z += other.z; return *this; }
    Vector3& Vector3::operator-=(const Vector3& other) { x -= other.x; y -= other.y; z -= other.z; return *this; }
    Vector3& Vector3::operator*=(const Vector3& other) { x *= other.x; y *= other.y; z *= other.z; return *this; }
    Vector3& Vector3::operator+=(float scalar) { x += scalar; y += scalar; z += scalar; return *this; }
    Vector3& Vector3::operator-=(float scalar) { x -= scalar; y -= scalar; z -= scalar; return *this; }
    Vector3& Vector3::operator*=(float scalar) { x *= scalar; y *= scalar; z *= scalar; return *this; }
    Vector3& Vector3::operator/=(float scalar) { x /= scalar; y /= scalar; z /= scalar; return *this; }

    Vector3 operator*(float scalar, const Vector3& v) { return v * scalar; }

    // Output stream operator
    std::ostream& operator<<(std::ostream& os, const Vector3& vec) {
        os << "(" << vec.x << ", " << vec.y << ", " << vec.z << ")";
        return os;
    }

    bool Vector3::operator==(const Vector3& other) const {
        return x == other.x && y == other.y && z == other.z;
    }

    bool Vector3::operator!=(const Vector3& other) const {
        return x != other.x || y != other.y || z != other.z;
    }

    bool Vector3::operator<(const Vector3& other) const {
        if (x != other.x) return x < other.x;
        if (y != other.y) return y < other.y;
        return z < other.z;
    }

    // L13 TODO 1: Implement Distance between two vectors (Manahttan, Euclidean, Squared)
    float Vector3::distanceMahattan(const Vector3& other) const {
        return std::abs(x - other.x) + std::abs(y - other.y) + std::abs(z - other.z);
    }

    float Vector3::distanceEuclidean(const Vector3& other) const {
        return std::sqrt(distanceSquared(other));
    }

    float Vector3::distanceSquared(const Vector3& other) const {
        float dx = x - other.x;
        float dy = y - other.y;
        float dz = z - other.z;
        return dx * dx + dy * dy + dz * dz;
    }
}