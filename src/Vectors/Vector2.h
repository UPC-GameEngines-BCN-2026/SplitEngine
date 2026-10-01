#pragma once
#include <iostream>
#include <cmath>

class Vector2 {
public:
    // Constructors
    Vector2();
    Vector2(float x, float y);

    // Getters and Setters
    float getX() const;
    void setX(float x);
    float getY() const;
    void setY(float y);

    // Vector operations
    float magnitude() const;
    float LengthSquared() const;
    Vector2 normalized() const;
    Vector2 operator+(const Vector2& other) const;
    Vector2 operator-(const Vector2& other) const;
    Vector2 operator-() const;
    Vector2 operator*(float scalar) const;
    Vector2 operator/(float scalar) const;
    Vector2& operator*=(float scalar);
    Vector2& operator=(const Vector2& other);

    bool operator==(const Vector2& other) const;
    bool operator!=(const Vector2& other) const;
    bool operator<(const Vector2& other) const;

    // L13 TODO 1: Implement Distance between two vectors (Manahttan, Euclidean, Squared)
    float distanceMahattan(const Vector2& other) const;
    float distanceEuclidean(const Vector2& other) const;
    float distanceSquared(const Vector2& other) const;

    // Output stream operator
    friend std::ostream& operator<<(std::ostream& os, const Vector2& vec);

private:
    float x;
    float y;
};