#include "../GlContextInternal.hpp"
#include "kit2d/core/Log.hpp"
#import <OpenGLES/EAGL.h>
#include <dlfcn.h>
#include <stdexcept>

namespace kit2d::platform {
    namespace {
        class Context final : public NativeGlContext {
            EAGLContext* context;

        public:
            explicit Context(const GlContextConfig& config) {
                if (config.api != GlApi::Embedded || config.major != 3 || config.minor != 0)
                    throw std::runtime_error(
                        "Kit2D: this platform supports offscreen OpenGL ES 3.0"
                    );
                context = [[EAGLContext alloc] initWithAPI:kEAGLRenderingAPIOpenGLES3];
                if (!context)
                    throw std::runtime_error("Kit2D: OpenGL ES 3.0 is unavailable");
            }
            State bind() override {
                State state { { (__bridge void*)[EAGLContext currentContext] } };
                if (![EAGLContext setCurrentContext:context])
                    throw std::runtime_error("Kit2D: cannot bind the offscreen OpenGL ES context");
                return state;
            }
            void restore(const State& state) noexcept override {
                if (![EAGLContext setCurrentContext:(__bridge EAGLContext*)state.handles[0]])
                    logError("Kit2D: could not restore the previous OpenGL ES context");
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
