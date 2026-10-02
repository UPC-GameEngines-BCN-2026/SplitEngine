#include "Vector2.h"
#include <PrintLog/Log.h>

// Constructors
Vector2::Vector2() : x(0), y(0) {}
Vector2::Vector2(float x, float y) : x(x), y(y) {}

const Vector2 Vector2::zero(0.0f, 0.0f);
const Vector2 Vector2::one(1.0f, 1.0f);

const Vector2 Vector2::right(1.0f, 0.0f);
const Vector2 Vector2::left(-1.0f, 0.0f);
const Vector2 Vector2::up(0.0f, 1.0f);
const Vector2 Vector2::down(0.0f, -1.0f);

// Getters
float Vector2::getX() const { return x; }
float Vector2::getY() const { return y; }

// Setters
void Vector2::setX(float x) { this->x = x; }
void Vector2::setY(float y) { this->y = y; }

float Vector2::Distance(Vector2 a, Vector2 b)
{
    float dx = b.x - a.x;
    float dy = b.y - a.y;

    return std::abs(dx * dx + dy * dy);
}

float Vector2::Lerp(float a, float b, float i)
{
    if (i > 1.0f || i < 0.0f) LOG_WARNING("Interpolation value is not allowed");
    return a + i * (b - a);
}

// Vector operations
float Vector2::magnitude() const {
    return std::sqrt(x * x + y * y);
}

float Vector2::LengthSquared() const {
    return x * x + y * y;
}

Vector2 Vector2::normalized() const {
    float mag = magnitude();
    return Vector2(x / mag, y / mag);
}

Vector2 Vector2::operator+(const Vector2& other) const {
    return Vector2(x + other.x, y + other.y);
}

Vector2 Vector2::operator-(const Vector2& other) const {
    return Vector2(x - other.x, y - other.y);
}
Vector2 Vector2::operator-() const{
    return Vector2(-x, -y);
}

Vector2 Vector2::operator*(float scalar) const {
    return Vector2(x * scalar, y * scalar);
}

Vector2 Vector2::operator/(float scalar) const {
    return Vector2(x / scalar, y / scalar);
}

Vector2& Vector2::operator*=(float scalar){
    x *= scalar;
    y *= scalar;
    return *this;
}

Vector2& Vector2::operator=(const Vector2 & other) {
    x = other.x;
    y = other.y;
    return *this;
}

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
    if (x != other.x) {
        return x < other.x;
    }
    return y < other.y;
}

// L13 TODO 1: Implement Distance between two vectors (Manahttan, Euclidean, Squared)
float Vector2::distanceMahattan(const Vector2& other) const {
    return std::abs(x - other.x) + std::abs(y - other.y);
}

float Vector2::distanceEuclidean(const Vector2& other) const {
    return std::sqrt(std::pow(x - other.x, 2) + std::pow(y - other.y, 2));
}

float Vector2::distanceSquared(const Vector2& other) const {
    return std::pow(x - other.x, 2) + std::pow(y - other.y, 2);
}