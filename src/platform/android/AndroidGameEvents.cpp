#include "kit2d/core/GameEvents.hpp"

#include <SDL3/SDL_system.h>
#include <jni.h>

#include <limits>

namespace kit2d {
    namespace {

        bool setPayloadString(JNIEnv& env, jobjectArray payload, jsize index, std::string_view text) {
            if (text.size() > static_cast<std::size_t>(std::numeric_limits<jsize>::max()))
                return false;

            const auto length = static_cast<jsize>(text.size());
            const jbyteArray bytes = env.NewByteArray(length);
            if (!bytes)
                return false;

            if (length)
                env.SetByteArrayRegion(bytes, 0, length, reinterpret_cast<const jbyte*>(text.data()));
            if (!env.ExceptionCheck())
                env.SetObjectArrayElement(payload, index, bytes);
            env.DeleteLocalRef(bytes);
            return !env.ExceptionCheck();
        }

        bool dispatchGameEvent(JNIEnv& env, std::string_view name, const GameEventParams& params) {
            const auto activity = static_cast<jobject>(SDL_GetAndroidActivity());
            if (!activity || env.ExceptionCheck())
                return false;
            const auto activityClass = env.GetObjectClass(activity);
            if (!activityClass)
                return false;
            const auto dispatch = env.GetMethodID(activityClass, "dispatchGameEvent", "([[B)Z");
            if (!dispatch)
                return false;

            const auto byteArrayClass = env.FindClass("[B");
            if (!byteArrayClass)
                return false;
            const auto payload = env.NewObjectArray(
                static_cast<jsize>(1 + 2 * params.size()), byteArrayClass, nullptr);
            if (!payload || !setPayloadString(env, payload, 0, name))
                return false;

            jsize index = 1;
            for (const auto& [key, value] : params) {
                if (!setPayloadString(env, payload, index++, key)
                    || !setPayloadString(env, payload, index++, value))
                    return false;
            }
            return env.CallBooleanMethod(activity, dispatch, payload) == JNI_TRUE;
        }

    }

    bool sendGameEvent(std::string_view name, const GameEventParams& params) {
        constexpr auto maxParams = (std::numeric_limits<jsize>::max() - 1) / 2;
        if (name.empty() || params.size() > static_cast<std::size_t>(maxParams))
            return false;

        auto* env = static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
        if (!env || env->ExceptionCheck())
            return false;
        if (env->PushLocalFrame(8) != JNI_OK) {
            env->ExceptionClear();
            return false;
        }

        const bool queued = dispatchGameEvent(*env, name, params);
        const bool failed = env->ExceptionCheck();
        if (failed)
            env->ExceptionClear();
        env->PopLocalFrame(nullptr);
        return queued && !failed;
    }

}
