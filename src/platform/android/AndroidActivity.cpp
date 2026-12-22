#include "kit2d/core/GameEvents.hpp"
#include "kit2d/core/Haptics.hpp"
#include "kit2d/core/System.hpp"
#include "kit2d/core/Err.hpp"
#include "kit2d/platform/android/Activity.hpp"

#include <SDL3/SDL_system.h>
#include <jni.h>

#include <limits>

namespace kit2d {
    namespace android {
        JNIEnv* environment() noexcept { return static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv()); }
        jobject activity() noexcept { return static_cast<jobject>(SDL_GetAndroidActivity()); }
        const char* internalStoragePath() noexcept { return SDL_GetAndroidInternalStoragePath(); }
        const char* externalStoragePath() noexcept { return SDL_GetAndroidExternalStoragePath(); }
    }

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

        template<class Call>
        bool dispatchToActivity(Call call) noexcept {
            auto* env = static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
            if (!env || env->ExceptionCheck())
                return false;
            if (env->PushLocalFrame(8) != JNI_OK) {
                env->ExceptionClear();
                return false;
            }

            const auto activity = static_cast<jobject>(SDL_GetAndroidActivity());
            const auto activityClass = activity && !env->ExceptionCheck() ? env->GetObjectClass(activity) : nullptr;
            const bool queued = activityClass && call(*env, activity, activityClass);
            const bool failed = env->ExceptionCheck();
            if (failed)
                env->ExceptionClear();
            env->PopLocalFrame(nullptr);
            return queued && !failed;
        }

        bool dispatchGameEvent(JNIEnv& env, jobject activity, jclass activityClass,
            std::string_view name, const GameEventParams& params) {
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

    bool hasKeyboard() noexcept {
        return dispatchToActivity([](JNIEnv& env, jobject activity, jclass type) {
            const auto method = env.GetMethodID(type, "hasPhysicalKeyboard", "()Z");
            return method && env.CallBooleanMethod(activity, method) == JNI_TRUE;
        });
    }

    std::uint32_t android::consumeRemoteDirections() {
        std::uint32_t result = 0;
        const bool ok = dispatchToActivity([&](JNIEnv& env, jobject activity, jclass type) {
            const auto method = env.GetMethodID(type, "consumeRemoteDirections", "()J");
            if (!method) return false;
            result = static_cast<std::uint32_t>(env.CallLongMethod(activity, method));
            return true;
        });
        if (!ok) throw Err("Cannot read the Android remote direction state");
        return result;
    }

    bool sendGameEvent(std::string_view name, const GameEventParams& params) {
        constexpr auto maxParams = (std::numeric_limits<jsize>::max() - 1) / 2;
        if (name.empty() || params.size() > static_cast<std::size_t>(maxParams))
            return false;

        return dispatchToActivity([&](JNIEnv& env, jobject activity, jclass activityClass) {
            return dispatchGameEvent(env, activity, activityClass, name, params);
        });
    }

    bool playHapticFeedback(HapticEffect effect) noexcept {
        return dispatchToActivity([effect](JNIEnv& env, jobject activity, jclass activityClass) {
            const auto dispatch = env.GetMethodID(activityClass, "dispatchHapticFeedback", "(I)Z");
            return dispatch && env.CallBooleanMethod(activity, dispatch, static_cast<jint>(effect)) == JNI_TRUE;
        });
    }

}
