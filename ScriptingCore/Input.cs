using System;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

namespace SplitEngine
{
    [StructLayout(LayoutKind.Sequential)]
    public class Input
    {
        public static bool anyKey { get { GetAnyKey_Native(out bool v); return v; } }
        public static bool anyKeyDown { get { GetAnyKeyDown_Native(out bool v); return v; } }

        [MethodImpl(MethodImplOptions.InternalCall)] static extern void GetAnyKey_Native(out bool v);
        [MethodImpl(MethodImplOptions.InternalCall)] static extern void GetAnyKeyDown_Native(out bool v);
    }
}