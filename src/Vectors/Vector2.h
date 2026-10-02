#pragma once
#include <iostream>
#include <cmath>

class Vector2 
{
public:
    // Constructors
    Vector2();
    Vector2(float x, float y);

    static const Vector2 zero;
    static const Vector2 one;

    static const Vector2 right;
    static const Vector2 left;
    static const Vector2 up;
    static const Vector2 down;

    // Getters
    float getX() const;
    float getY() const;
    float getZ() const;

    // Setters
    void setX(float x);
    void setY(float y);
    void setZ(float z);

    // Methods
    static float Distance(Vector2 a, Vector2 b);
    static float Lerp(float initialValue, float finalValue, float interpolation);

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