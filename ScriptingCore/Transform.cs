using System.Runtime.CompilerServices;

namespace SplitEngine
{
    public class Transform
    {
        internal ulong gameObjectId;

        internal Transform(ulong id) { gameObjectId = id; }

        public Vector3 position
        {
            get { GetWorldPosition_Native(gameObjectId, out Vector3 v); return v; }
            set { SetWorldPosition_Native(gameObjectId, ref value); }
        }

        public Vector3 localPosition
        {
            get { GetLocalPosition_Native(gameObjectId, out Vector3 v); return v; }
            set { SetLocalPosition_Native(gameObjectId, ref value); }
        }

        public Vector3 scale
        {
            get { GetWorldScale_Native(gameObjectId, out Vector3 v); return v; }
            set { SetWorldScale_Native(gameObjectId, ref value); }
        }

        public Vector3 localScale
        {
            get { GetLocalScale_Native(gameObjectId, out Vector3 v); return v; }
            set { SetLocalScale_Native(gameObjectId, ref value); }
        }

        public void Translate(Vector3 delta) => localPosition = localPosition + delta;

        [MethodImpl(MethodImplOptions.InternalCall)] static extern void GetWorldPosition_Native(ulong id, out Vector3 v);
        [MethodImpl(MethodImplOptions.InternalCall)] static extern void SetWorldPosition_Native(ulong id, ref Vector3 v);

        [MethodImpl(MethodImplOptions.InternalCall)] static extern void GetLocalPosition_Native(ulong id, out Vector3 v);
        [MethodImpl(MethodImplOptions.InternalCall)] static extern void SetLocalPosition_Native(ulong id, ref Vector3 v);

        [MethodImpl(MethodImplOptions.InternalCall)] static extern void GetWorldScale_Native(ulong id, out Vector3 v);
        [MethodImpl(MethodImplOptions.InternalCall)] static extern void SetWorldScale_Native(ulong id, ref Vector3 v);

        [MethodImpl(MethodImplOptions.InternalCall)] static extern void GetLocalScale_Native(ulong id, out Vector3 v);
        [MethodImpl(MethodImplOptions.InternalCall)] static extern void SetLocalScale_Native(ulong id, ref Vector3 v);
    }
}