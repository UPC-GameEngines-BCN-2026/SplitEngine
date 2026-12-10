using System;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

namespace SplitEngine
{
    [StructLayout(LayoutKind.Sequential)]
    public class Time
    {
        public static float deltaTime           { get { GetDeltaTime_Native(out float v); return v; } }
        public static float time                { get { GetTime_Native(out float v); return v; } }
        public static float unscaledDeltaTime   { get { GetUnscaledDeltaTime_Native(out float v); return v; } }
        public static float unscaledTime        { get { GetUnscaledTime_Native(out float v); return v; } }
        public static float maxDeltaTime        { get { GetMaxDeltaTime_Native(out float v); return v; } }
        public static float fps                 { get { GetFps_Native(out float v); return v; } }

        public static float timeScale
        {
            get { GetTimeScale_Native(out float v); return v; }
            set { SetTimeScale_Native(ref value); }
        }

        public static float targetFrameRate
        {
            get { GetTargetFrameRate_Native(out float v); return v; }
            set { SetTargetFrameRate_Native(ref value); }
        }

        [MethodImpl(MethodImplOptions.InternalCall)] static extern void GetDeltaTime_Native(out float v);
        [MethodImpl(MethodImplOptions.InternalCall)] static extern void GetTime_Native(out float v);
        [MethodImpl(MethodImplOptions.InternalCall)] static extern void GetUnscaledDeltaTime_Native(out float v);
        [MethodImpl(MethodImplOptions.InternalCall)] static extern void GetUnscaledTime_Native(out float v);
        [MethodImpl(MethodImplOptions.InternalCall)] static extern void GetMaxDeltaTime_Native(out float v);
        [MethodImpl(MethodImplOptions.InternalCall)] static extern void GetFps_Native(out float v);

        [MethodImpl(MethodImplOptions.InternalCall)] static extern void GetTimeScale_Native(out float v);
        [MethodImpl(MethodImplOptions.InternalCall)] static extern void SetTimeScale_Native(ref float v);

        [MethodImpl(MethodImplOptions.InternalCall)] static extern void GetTargetFrameRate_Native(out float v);
        [MethodImpl(MethodImplOptions.InternalCall)] static extern void SetTargetFrameRate_Native(ref float v);
    }
}