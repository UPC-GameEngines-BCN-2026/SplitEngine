#pragma once
#include <cmath>

namespace Engine
{
    namespace Mathf
    {
        constexpr float PI = 3.14159265358979f;
        constexpr float Deg2Rad = PI / 180.0f;
        constexpr float Rad2Deg = 180.0f / PI;
        constexpr float Epsilon = 1e-6f;

        inline float Radians(float deg) { return deg * Deg2Rad; }
        inline float Degrees(float rad) { return rad * Rad2Deg; }

        inline float Clamp(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
        inline float Clamp01(float v) { return Clamp(v, 0.0f, 1.0f); }

        inline float Lerp(float a, float b, float t) { return a + Clamp01(t) * (b - a); }
        inline float LerpUnclamped(float a, float b, float t) { return a + t * (b - a); }

        inline bool Approximately(float a, float b) { return std::abs(a - b) <= Epsilon; }
    }
}