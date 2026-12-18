#pragma once
#include <iostream>
#include <cmath>
#include "Vector2.h"
#include "Vector3.h"

namespace Engine
{
    class Vector4
    {
    public:
        // Constructors
        Vector4();
        Vector4(float x, float y, float z, float w);
        explicit Vector4(const Vector3& xyz, float w = 0.0f);

        static const Vector4 zero;
        static const Vector4 one;

        // Methods
        static float Distance(const Vector4& a, const Vector4& b);   // Euclidean distance
        static float Dot(const Vector4& a, const Vector4& b);
        static float Lerp(float initialValue, float finalValue, float interpolation);
        static Vector4 Lerp(const Vector4& a, const Vector4& b, float t);

        // Vector operations
        float magnitude() const;
        float LengthSquared() const;
        Vector4 normalized() const;

        Vector4 operator+(const Vector2& other) const;
        Vector4 operator+(const Vector3& other) const;
        Vector4 operator+(const Vector4& other) const;

        Vector4 operator-(const Vector2& other) const;
        Vector4 operator-(const Vector3& other) const;
        Vector4 operator-(const Vector4& other) const;
        Vector4 operator-() const;

        Vector4 operator*(float scalar) const;
        Vector4 operator/(float scalar) const;

        Vector4& operator+=(const Vector4& other);
        Vector4& operator-=(const Vector4& other);
        Vector4& operator*=(const Vector4& other);

        Vector4& operator+=(float scalar);
        Vector4& operator-=(float scalar);
        Vector4& operator*=(float scalar);
        Vector4& operator/=(float scalar);

        bool operator==(const Vector4& other) const;
        bool operator!=(const Vector4& other) const;
        bool operator<(const Vector4& other) const;

        // L13 TODO 1: Implement Distance between two vectors (Manahttan, Euclidean, Squared)
        float distanceMahattan(const Vector4& other) const;
        float distanceEuclidean(const Vector4& other) const;
        float distanceSquared(const Vector4& other) const;

        // Output stream operator
        friend std::ostream& operator<<(std::ostream& os, const Vector4& vec);

        float x;
        float y;
        float z;
        float w;
    };

    Vector4 operator*(float scalar, const Vector4& v);
}