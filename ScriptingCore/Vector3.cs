using System;
using System.Runtime.InteropServices;

namespace SplitEngine
{
    [StructLayout(LayoutKind.Sequential)]
    public struct Vector3 : IEquatable<Vector3>
    {
        public float x, y, z;

        public Vector3(float x, float y, float z) { this.x = x; this.y = y; this.z = z; }
        public Vector3(Vector2 xy, float z = 0f) { x = xy.x; y = xy.y; this.z = z; }

        public static Vector3 zero      => new (0f, 0f, 0f);
        public static Vector3 one       => new (1f, 1f, 1f);
        public static Vector3 right     => new (1f, 0f, 0f);
        public static Vector3 left      => new (-1f, 0f, 0f);
        public static Vector3 up        => new (0f, 1f, 0f);
        public static Vector3 down      => new (0f, -1f, 0f);
        public static Vector3 forward   => new (0f, 0f, 1f);
        public static Vector3 back      => new (0f, 0f, -1f);

        //public float magnitude => Mathf.Sqrt(x * x + y * y + z * z);
        public float sqrMagnitude => x * x + y * y + z * z;
        //public Vector3 normalized
        //{
        //    get { float l = magnitude; return l > 0f ? this / l : zero; }
        //}

        //public static float Distance(Vector3 a, Vector3 b) => (b - a).magnitude;
        public static float Dot(Vector3 a, Vector3 b) => a.x * b.x + a.y * b.y + a.z * b.z;
        public static Vector3 Cross(Vector3 a, Vector3 b) => new Vector3(
            a.y * b.z - a.z * b.y,
            a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x);
        //public static Vector3 Lerp(Vector3 a, Vector3 b, float t) { t = Mathf.Clamp01(t); return a + (b - a) * t; }
        public static Vector3 Scale(Vector3 a, Vector3 b) => new Vector3(a.x * b.x, a.y * b.y, a.z * b.z);

        public static Vector3 operator +(Vector3 a, Vector3 b)  => new Vector3(a.x + b.x, a.y + b.y, a.z + b.z);
        public static Vector3 operator -(Vector3 a, Vector3 b)  => new Vector3(a.x - b.x, a.y - b.y, a.z - b.z);
        public static Vector3 operator -(Vector3 v)             => new Vector3(-v.x, -v.y, -v.z);
        public static Vector3 operator *(Vector3 v, float s)    => new Vector3(v.x * s, v.y * s, v.z * s);
        public static Vector3 operator *(float s, Vector3 v)    => v * s;
        public static Vector3 operator /(Vector3 v, float s)    => new Vector3(v.x / s, v.y / s, v.z / s);

        public static bool operator ==(Vector3 a, Vector3 b) => a.x == b.x && a.y == b.y && a.z == b.z;
        public static bool operator !=(Vector3 a, Vector3 b) => !(a == b);
        public bool Equals(Vector3 o) => this == o;
        public override bool Equals(object obj) => obj is Vector3 o && this == o;
        public override int GetHashCode() => x.GetHashCode() ^ (y.GetHashCode() << 2) ^ (z.GetHashCode() >> 2);

        public override string ToString() => $"({x}, {y}, {z})";
    }
}