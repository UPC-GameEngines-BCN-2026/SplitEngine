using System;
using System.Runtime.InteropServices;

namespace SplitEngine
{
    [StructLayout(LayoutKind.Sequential)]
    public struct Vector4 : IEquatable<Vector4>
    {
        public float x, y, z, w;

        public Vector4(float x, float y, float z, float w) { this.x = x; this.y = y; this.z = z; this.w = w; }
        public Vector4(Vector2 xy, float z = 0f, float w = 0f) { x = xy.x; y = xy.y; this.z = z; this.w = w; }
        public Vector4(Vector3 xyz, float w = 0f) { x = xyz.x; y = xyz.y; z = xyz.z; this.w = w; }

        public static Vector4 zero  => new(0f, 0f, 0f, 0f);
        public static Vector4 one   => new(1f, 1f, 1f, 1f);

        //public float magnitude => Mathf.Sqrt(sqrMagnitude);
        public float sqrMagnitude => x * x + y * y + z * z + w * w;
        //public Vector4 normalized
        //{
        //    get { float l = magnitude; return l > 0f ? this / l : zero; }
        //}

        //public static float Distance(Vector4 a, Vector4 b) => (b - a).magnitude;
        public static float Dot(Vector4 a, Vector4 b) => a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
        //public static Vector4 Lerp(Vector4 a, Vector4 b, float t) { t = Mathf.Clamp01(t); return a + (b - a) * t; }

        public static Vector4 operator +(Vector4 a, Vector4 b) => new(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w);
        public static Vector4 operator -(Vector4 a, Vector4 b) => new(a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w);
        public static Vector4 operator -(Vector4 v) => new(-v.x, -v.y, -v.z, -v.w);
        public static Vector4 operator *(Vector4 v, float s) => new(v.x * s, v.y * s, v.z * s, v.w * s);
        public static Vector4 operator *(float s, Vector4 v) => v * s;
        public static Vector4 operator /(Vector4 v, float s) => new(v.x / s, v.y / s, v.z / s, v.w / s);

        public static bool operator ==(Vector4 a, Vector4 b) => a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
        public static bool operator !=(Vector4 a, Vector4 b) => !(a == b);
        public bool Equals(Vector4 o) => this == o;
        public override bool Equals(object obj) => obj is Vector4 o && this == o;
        public override int GetHashCode() => x.GetHashCode() ^ (y.GetHashCode() << 2) ^ (z.GetHashCode() >> 2) ^ (w.GetHashCode() >> 1);

        public override string ToString() => $"({x}, {y}, {z}, {w})";
    }
}