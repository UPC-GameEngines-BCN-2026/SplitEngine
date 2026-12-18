#include "ScriptBindings.h"

#include <mono/metadata/loader.h>
#include <GameObject/GameObject.h>
#include <Utility/Time.h>
#include <PrintLog/Log.h>

namespace Engine
{
    static_assert(sizeof(Vector3) == sizeof(float) * 3, "Vector3 must be 3 packed floats to match C#");

    namespace
    {
        void Transform_GetWorldPosition(uint64_t id, Vector3* out)
        {
            auto go = GameObject::FindById(id);
            if (!go) { *out = Vector3::zero; return; }
            *out = go->transform->GetWorldPosition();
        }

        void Transform_SetWorldPosition(uint64_t id, Vector3* value)
        {
            auto go = GameObject::FindById(id);
            if (!go) return;
            go->transform->SetWorldPosition(*value);
        }


        void Transform_GetLocalPosition(uint64_t id, Vector3* out)
        {
            auto go = GameObject::FindById(id);
            if (!go) { *out = Vector3::zero; return; }
            *out = go->transform->localPosition;
        }

        void Transform_SetLocalPosition(uint64_t id, Vector3* value)
        {
            auto go = GameObject::FindById(id);
            if (!go) return;
            go->transform->localPosition = *value;
        }


        void Transform_GetWorldScale(uint64_t id, Vector3* out)
        {
            auto go = GameObject::FindById(id);
            if (!go) { *out = Vector3::one; return; }
            *out = go->transform->GetWorldScale();
        }

        void Transform_SetWorldScale(uint64_t id, Vector3* value)
        {
            auto go = GameObject::FindById(id);
            if (!go) return;
            go->transform->SetWorldScale(*value);
        }

        void Transform_GetLocalScale(uint64_t id, Vector3* out)
        {
            auto go = GameObject::FindById(id);
            if (!go) { *out = Vector3::one; return; }
            *out = go->transform->localScale;
        }

        void Transform_SetLocalScale(uint64_t id, Vector3* value)
        {
            auto go = GameObject::FindById(id);
            if (!go) return;
            go->transform->localScale = *value;
        }
    }

    namespace
    {
        void Time_GetDeltaTime(float* out) { *out = Time::deltaTime; }
        void Time_GetTime(float* out) { *out = Time::time; }
        void Time_GetUnscaledDeltaTime(float* out) { *out = Time::unscaledDeltaTime; }
        void Time_GetUnscaledTime(float* out) { *out = Time::unscaledTime; }
        void Time_GetMaxDeltaTime(float* out) { *out = Time::maxDeltaTime; }
        void Time_GetFps(float* out) { *out = Time::fps; }

        void Time_GetTimeScale(float* out) { *out = Time::timeScale; }
        void Time_SetTimeScale(float* value) { Time::timeScale = *value; }

        void Time_GetTargetFrameRate(int* out) { *out = Time::targetFrameRate; }
        void Time_SetTargetFrameRate(int* value) { Time::targetFrameRate = *value; }
    }

    void ScriptBindings::RegisterAll()
    {
#define ADD_INTERNAL_CALL(Class, Name) \
    mono_add_internal_call("SplitEngine." #Class "::" #Name "_Native", (const void*)&Class##_##Name)

        ADD_INTERNAL_CALL(Transform, GetWorldPosition);
        ADD_INTERNAL_CALL(Transform, SetWorldPosition);

        ADD_INTERNAL_CALL(Transform, GetLocalPosition);
        ADD_INTERNAL_CALL(Transform, SetLocalPosition);

        ADD_INTERNAL_CALL(Transform, GetWorldScale);
        ADD_INTERNAL_CALL(Transform, SetWorldScale);

        ADD_INTERNAL_CALL(Transform, GetLocalScale);
        ADD_INTERNAL_CALL(Transform, SetLocalScale);

        ADD_INTERNAL_CALL(Time, GetDeltaTime);
        ADD_INTERNAL_CALL(Time, GetTime);
        ADD_INTERNAL_CALL(Time, GetUnscaledDeltaTime);
        ADD_INTERNAL_CALL(Time, GetUnscaledTime);
        ADD_INTERNAL_CALL(Time, GetMaxDeltaTime);
        ADD_INTERNAL_CALL(Time, GetFps);

        ADD_INTERNAL_CALL(Time, GetTimeScale);
        ADD_INTERNAL_CALL(Time, SetTimeScale);

        ADD_INTERNAL_CALL(Time, GetTargetFrameRate);
        ADD_INTERNAL_CALL(Time, SetTargetFrameRate);
    }
}