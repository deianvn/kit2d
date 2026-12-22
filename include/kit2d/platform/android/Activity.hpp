#pragma once

#include <jni.h>
#include <cstdint>

namespace kit2d::android {
    JNIEnv* environment() noexcept;
    // Local reference for the current JNI frame; the caller releases it.
    jobject activity() noexcept;
    const char* internalStoragePath() noexcept;
    const char* externalStoragePath() noexcept;
    std::uint32_t consumeRemoteDirections();
}
