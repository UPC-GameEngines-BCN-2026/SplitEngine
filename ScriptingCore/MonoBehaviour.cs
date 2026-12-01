using System.Runtime.CompilerServices;

namespace SplitEngine
{
    public class MonoBehaviour
    {
        internal ulong internalGameObjectId;

        private Transform _transform;

        public Transform transform => _transform ??= new Transform(internalGameObjectId);

        public string name => GetName_Native(internalGameObjectId);

        [MethodImpl(MethodImplOptions.InternalCall)]
        private static extern string GetName_Native(ulong gameObjectId);
    }
}