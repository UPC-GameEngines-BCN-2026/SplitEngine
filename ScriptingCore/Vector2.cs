using System;
using System.Runtime.InteropServices;

namespace SplitEngine
{
    [StructLayout(LayoutKind.Sequential)]
    public struct Vector2 : IEquatable<Vector2>
    {
        public float x, y;

        public Vector2(float x, float y) { this.x = x; this.y = y; }

        public static Vector2 zero  => new Vector2(0f, 0f);
        public static Vector2 one   => new Vector2(1f, 1f);
        public static Vector2 right => new Vector2(1f, 0f);
        public static Vector2 left  => new Vector2(-1f, 0f);
        public static Vector2 up    => new Vector2(0f, 1f);
        public static Vector2 down  => new Vector2(0f, -1f);

        //public float magnitude => Mathf.Sqrt(x * x + y * y);
        public float sqrMagnitude => x * x + y * y;
        //public Vector2 normalized
        //{
        //    get { float l = magnitude; return l > 0f ? this / l : zero; }
        //}

        //public static float Distance(Vector2 a, Vector2 b) => (b - a).magnitude;
        public static float Dot(Vector2 a, Vector2 b) => a.x * b.x + a.y * b.y;
        //public static Vector2 Lerp(Vector2 a, Vector2 b, float t) { t = Mathf.Clamp01(t); return a + (b - a) * t; }
        public static Vector2 Scale(Vector2 a, Vector2 b) => new Vector2(a.x * b.x, a.y * b.y);

        public static Vector2 operator +(Vector2 a, Vector2 b) => new Vector2(a.x + b.x, a.y + b.y);
        public static Vector2 operator -(Vector2 a, Vector2 b) => new Vector2(a.x - b.x, a.y - b.y);
        public static Vector2 operator -(Vector2 v) => new Vector2(-v.x, -v.y);
        public static Vector2 operator *(Vector2 v, float s) => new Vector2(v.x * s, v.y * s);
        public static Vector2 operator *(float s, Vector2 v) => v * s;
        public static Vector2 operator /(Vector2 v, float s) => new Vector2(v.x / s, v.y / s);

        public static bool operator ==(Vector2 a, Vector2 b) => a.x == b.x && a.y == b.y;
        public static bool operator !=(Vector2 a, Vector2 b) => !(a == b);
        public bool Equals(Vector2 o) => this == o;
        public override bool Equals(object obj) => obj is Vector2 o && this == o;
        public override int GetHashCode() => x.GetHashCode() ^ (y.GetHashCode() << 2);

        public override string ToString() => $"({x}, {y})";
    }
}