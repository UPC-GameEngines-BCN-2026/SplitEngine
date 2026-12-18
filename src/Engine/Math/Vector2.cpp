#include "Vector2.h"
#include "Mathf.h"
#include <PrintLog/Log.h>

namespace Engine
{
    // Constructors
    Vector2::Vector2() : x(0), y(0) {}
    Vector2::Vector2(float x, float y) : x(x), y(y) {}

    const Vector2 Vector2::zero(0.0f, 0.0f);
    const Vector2 Vector2::one(1.0f, 1.0f);

    const Vector2 Vector2::right(1.0f, 0.0f);
    const Vector2 Vector2::left(-1.0f, 0.0f);
    const Vector2 Vector2::up(0.0f, 1.0f);
    const Vector2 Vector2::down(0.0f, -1.0f);

    float Vector2::Distance(const Vector2& a, const Vector2& b)
    {
        return (b - a).magnitude();
    }

    float Vector2::Dot(const Vector2& a, const Vector2& b)
    {
        return a.x * b.x + a.y * b.y;
    }

    float Vector2::Lerp(float a, float b, float i)
    {
        if (i > 1.0f || i < 0.0f) LOG_WARNING("Interpolation value is not allowed");
        return a + i * (b - a);
    }

    Vector2 Vector2::Lerp(const Vector2& a, const Vector2& b, float t)
    {
        t = Mathf::Clamp01(t);
        return a + (b - a) * t;
    }

    // Vector operations
    float Vector2::magnitude() const {
        return std::sqrt(LengthSquared());
    }

    float Vector2::LengthSquared() const {
        return x * x + y * y;
    }

    Vector2 Vector2::normalized() const {
        float length = magnitude();
        if (length > 0.0f) return *this / length;

        return Vector2::zero;
    }

    Vector2 Vector2::operator+(const Vector2& other) const { return Vector2(x + other.x, y + other.y); }
    Vector2 Vector2::operator-(const Vector2& other) const { return Vector2(x - other.x, y - other.y); }
    Vector2 Vector2::operator-() const { return Vector2(-x, -y); }
    Vector2 Vector2::operator*(float scalar) const { return Vector2(x * scalar, y * scalar); }
    Vector2 Vector2::operator/(float scalar) const { return Vector2(x / scalar, y / scalar); }

    Vector2& Vector2::operator+=(const Vector2& other) { x += other.x; y += other.y; return *this; }
    Vector2& Vector2::operator-=(const Vector2& other) { x -= other.x; y -= other.y; return *this; }
    Vector2& Vector2::operator*=(const Vector2& other) { x *= other.x; y *= other.y; return *this; }
    Vector2& Vector2::operator+=(float scalar) { x += scalar; y += scalar; return *this; }
    Vector2& Vector2::operator-=(float scalar) { x -= scalar; y -= scalar; return *this; }
    Vector2& Vector2::operator*=(float scalar) { x *= scalar; y *= scalar; return *this; }
    Vector2& Vector2::operator/=(float scalar) { x /= scalar; y /= scalar; return *this; }

    Vector2 operator*(float scalar, const Vector2& v) { return v * scalar; }

    // Output stream operator
    std::ostream& operator<<(std::ostream& os, const Vector2& vec) {
        os << "(" << vec.x << ", " << vec.y << ")";
        return os;
    }

    bool Vector2::operator==(const Vector2& other) const {
        return x == other.x && y == other.y;
    }

    bool Vector2::operator!=(const Vector2& other) const {
        return x != other.x || y != other.y;
    }

    bool Vector2::operator<(const Vector2& other) const {
        if (x != other.x) return x < other.x;
        return y < other.y;
    }

    // L13 TODO 1: Implement Distance between two vectors (Manahttan, Euclidean, Squared)
    float Vector2::distanceMahattan(const Vector2& other) const {
        return std::abs(x - other.x) + std::abs(y - other.y);
    }

    float Vector2::distanceEuclidean(const Vector2& other) const {
        return std::sqrt(distanceSquared(other));
    }

    float Vector2::distanceSquared(const Vector2& other) const {
        float dx = x - other.x;
        float dy = y - other.y;
        return dx * dx + dy * dy;
    }
}