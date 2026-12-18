#pragma once
#include <iostream>
#include <cmath>
#include "Vector2.h"

namespace Engine
{
    class Vector3
    {
    public:
        // Constructors
        Vector3();
        Vector3(float x, float y, float z);
        explicit Vector3(const Vector2& xy, float z = 0.0f);

        static const Vector3 zero;
        static const Vector3 one;

        static const Vector3 right;
        static const Vector3 left;
        static const Vector3 up;
        static const Vector3 down;

        static const Vector3 forward;
        static const Vector3 back;

        // Methods
        static float Distance(const Vector3& a, const Vector3& b);   // Euclidean distance
        static float Dot(const Vector3& a, const Vector3& b);
        static Vector3 Cross(const Vector3& a, const Vector3& b);
        static float Lerp(float initialValue, float finalValue, float interpolation);
        static Vector3 Lerp(const Vector3& a, const Vector3& b, float t);

        // Vector operations
        float magnitude() const;        // Use when the real length is needed
        float LengthSquared() const;    // Use to compare lengths (faster)
        Vector3 normalized() const;

        Vector3 operator+(const Vector3& other) const;
        Vector3 operator+(const Vector2& other) const;
        Vector3 operator-(const Vector3& other) const;
        Vector3 operator-(const Vector2& other) const;
        Vector3 operator/(const Vector3& other) const;
        Vector3 operator-() const;
        Vector3 operator*(float scalar) const;
        Vector3 operator/(float scalar) const;

        Vector3& operator+=(const Vector3& other);
        Vector3& operator-=(const Vector3& other);
        Vector3& operator*=(const Vector3& other);
        Vector3& operator+=(float scalar);
        Vector3& operator-=(float scalar);
        Vector3& operator*=(float scalar);
        Vector3& operator/=(float scalar);

        bool operator==(const Vector3& other) const;
        bool operator!=(const Vector3& other) const;
        bool operator<(const Vector3& other) const;

        // L13 TODO 1: Implement Distance between two vectors (Manahttan, Euclidean, Squared)
        float distanceMahattan(const Vector3& other) const;
        float distanceEuclidean(const Vector3& other) const;
        float distanceSquared(const Vector3& other) const;

        // Output stream operator
        friend std::ostream& operator<<(std::ostream& os, const Vector3& vec);

        float x;
        float y;
        float z;
    };

    Vector3 operator*(float scalar, const Vector3& v);
}