#pragma once
#include "kit2d/core/OffscreenGlContext.hpp"

namespace kit2d::platform {
    struct NativeGlContext {
        struct State {
            std::array<void*, 4> handles {};
            unsigned api {};
        };
        virtual ~NativeGlContext() = default;
        virtual State bind() = 0;
        virtual void restore(const State&) noexcept = 0;
        virtual OffscreenGlContext::Proc getProcAddress(const char*) const = 0;
    };
    std::unique_ptr<NativeGlContext> createOffscreenGlContext(const GlContextConfig&);
}
