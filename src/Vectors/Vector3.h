#pragma once
#include <iostream>
#include <cmath>
#include "Vector2.h"

class Vector3 {
public:
    // Constructors
    Vector3();
    Vector3(float x, float y, float z);

    static const Vector3 zero;

    // Getters and Setters
    float getX() const;
    void setX(float x);
    float getY() const;
    void setY(float y);
    float getZ() const;
    void setZ(float z);

    // Vector operations
    float magnitude() const;
    float LengthSquared() const;
    Vector3 normalized() const;
    Vector3 operator+(const Vector3& other) const;
    Vector3 operator+(const Vector2& other) const;
    Vector3 operator-(const Vector3& other) const;
    Vector3 operator-(const Vector2& other) const;
    Vector3 operator-() const;
    Vector3 operator*(float scalar) const;
    Vector3 operator/(float scalar) const;
    Vector3& operator*=(float scalar);
    Vector3& operator=(const Vector3& other);

    bool operator==(const Vector3& other) const;
    bool operator!=(const Vector3& other) const;
    bool operator<(const Vector3& other) const;

    // L13 TODO 1: Implement Distance between two vectors (Manahttan, Euclidean, Squared)
    float distanceMahattan(const Vector3& other) const;
    float distanceEuclidean(const Vector3& other) const;
    float distanceSquared(const Vector3& other) const;

    // Output stream operator
    friend std::ostream& operator<<(std::ostream& os, const Vector3& vec);

private:
    float x;
    float y;
    float z;
};