using System.Runtime.CompilerServices;

namespace SplitEngine
{
    public static class Debug
    {
        public static void Log(string message) => Log_Native(message);

        [MethodImpl(MethodImplOptions.InternalCall)]
        private static extern void Log_Native(string message);
    }
}