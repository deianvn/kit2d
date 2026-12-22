#include "../GlContextInternal.hpp"
#include "kit2d/core/Log.hpp"
#define GL_SILENCE_DEPRECATION
#include <OpenGL/OpenGL.h>
#include <dlfcn.h>
#include <stdexcept>

namespace kit2d::platform {
    namespace {
        class Context final : public NativeGlContext {
            CGLContextObj context {};

        public:
            explicit Context(const GlContextConfig& config) {
                if (config.api != GlApi::Core || config.major > 4 ||
                    (config.major == 4 && config.minor > 1))
                    throw std::runtime_error(
                        "Kit2D: macOS offscreen rendering requires OpenGL Core <= 4.1"
                    );
                const CGLPixelFormatAttribute attributes[] { kCGLPFAOpenGLProfile,
                    static_cast<CGLPixelFormatAttribute>(kCGLOGLPVersion_GL4_Core),
                    kCGLPFAAccelerated, kCGLPFAAllowOfflineRenderers,
                    static_cast<CGLPixelFormatAttribute>(0) };
                CGLPixelFormatObj format {};
                GLint count {};
                auto result = CGLChoosePixelFormat(attributes, &format, &count);
                if (result != kCGLNoError || !format)
                    throw std::runtime_error("Kit2D: no offscreen OpenGL pixel format");
                result = CGLCreateContext(format, nullptr, &context);
                CGLDestroyPixelFormat(format);
                if (result != kCGLNoError)
                    throw std::runtime_error(CGLErrorString(result));
            }
            ~Context() override {
                if (context)
                    CGLDestroyContext(context);
            }
            State bind() override {
                State state { { CGLGetCurrentContext() } };
                const auto result = CGLSetCurrentContext(context);
                if (result != kCGLNoError)
                    throw std::runtime_error(CGLErrorString(result));
                return state;
            }
            void restore(const State& state) noexcept override {
                if (CGLSetCurrentContext(static_cast<CGLContextObj>(state.handles[0])) !=
                    kCGLNoError)
                    logError("Kit2D: could not restore the previous OpenGL context");
            }
            OffscreenGlContext::Proc getProcAddress(const char* name) const override {
                return reinterpret_cast<OffscreenGlContext::Proc>(dlsym(RTLD_DEFAULT, name));
            }
        };
    }
    std::unique_ptr<NativeGlContext> createOffscreenGlContext(const GlContextConfig& config) {
        return std::make_unique<Context>(config);
    }
}
