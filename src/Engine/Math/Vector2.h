#pragma once
#include <iostream>
#include <cmath>

namespace Engine
{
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

        // Methods
        static float Distance(const Vector2& a, const Vector2& b);   // Euclidean distance
        static float Dot(const Vector2& a, const Vector2& b);
        static float Lerp(float initialValue, float finalValue, float interpolation);
        static Vector2 Lerp(const Vector2& a, const Vector2& b, float t);

        // Vector operations
        float magnitude() const;        // Use when the real length is needed
        float LengthSquared() const;    // Use to compare lengths (faster)
        Vector2 normalized() const;

        Vector2 operator+(const Vector2& other) const;
        Vector2 operator-(const Vector2& other) const;
        Vector2 operator-() const;
        Vector2 operator*(float scalar) const;
        Vector2 operator/(float scalar) const;

        Vector2& operator+=(const Vector2& other);
        Vector2& operator-=(const Vector2& other);
        Vector2& operator*=(const Vector2& other);
        Vector2& operator+=(float scalar);
        Vector2& operator-=(float scalar);
        Vector2& operator*=(float scalar);
        Vector2& operator/=(float scalar);

        bool operator==(const Vector2& other) const;
        bool operator!=(const Vector2& other) const;
        bool operator<(const Vector2& other) const;

        // L13 TODO 1: Implement Distance between two vectors (Manahttan, Euclidean, Squared)
        float distanceMahattan(const Vector2& other) const;
        float distanceEuclidean(const Vector2& other) const;
        float distanceSquared(const Vector2& other) const;

        // Output stream operator
        friend std::ostream& operator<<(std::ostream& os, const Vector2& vec);

        float x;
        float y;
    };

    Vector2 operator*(float scalar, const Vector2& v);
}