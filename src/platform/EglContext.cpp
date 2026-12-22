#include "GlContextInternal.hpp"
#include "kit2d/core/Log.hpp"
#include <EGL/egl.h>
#include <dlfcn.h>
#include <stdexcept>
#include <mutex>

namespace kit2d::platform {
    namespace {
        struct DisplayConnection {
            EGLDisplay display { eglGetDisplay(EGL_DEFAULT_DISPLAY) };
            bool owned {};
            DisplayConnection() {
                if (display == EGL_NO_DISPLAY)
                    throw std::runtime_error("Kit2D: EGL display is unavailable");
                owned = eglQueryString(display, EGL_VERSION) == nullptr;
                if (owned && !eglInitialize(display, nullptr, nullptr))
                    throw std::runtime_error("Kit2D: EGL display initialization failed");
            }
            ~DisplayConnection() {
                if (owned)
                    eglTerminate(display);
            }
        };
        std::shared_ptr<DisplayConnection> openDisplay() {
            static std::mutex mutex;
            static std::weak_ptr<DisplayConnection> existing;
            std::lock_guard lock(mutex);
            auto connection = existing.lock();
            if (!connection) {
                connection = std::make_shared<DisplayConnection>();
                existing = connection;
            }
            return connection;
        }
        class Context final : public NativeGlContext {
            std::shared_ptr<DisplayConnection> connection;
            EGLDisplay display { EGL_NO_DISPLAY };
            EGLContext context { EGL_NO_CONTEXT };
            EGLSurface surface { EGL_NO_SURFACE };
            void close() noexcept {
                if (surface != EGL_NO_SURFACE)
                    eglDestroySurface(display, surface);
                if (context != EGL_NO_CONTEXT)
                    eglDestroyContext(display, context);
            }

        public:
            explicit Context(const GlContextConfig& config) {
                if (config.api != GlApi::Embedded || config.major != 3 || config.minor != 0)
                    throw std::runtime_error(
                        "Kit2D: EGL offscreen rendering supports OpenGL ES 3.0"
                    );
                connection = openDisplay();
                display = connection->display;
                const auto previousApi = eglQueryAPI();
                EGLConfig format {};
                EGLint count {};
                const EGLint attributes[] { EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE,
                    0x0040 /* EGL_OPENGL_ES3_BIT */, EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8,
                    EGL_BLUE_SIZE, 8, EGL_NONE };
                const EGLint size[] { EGL_WIDTH, 1, EGL_HEIGHT, 1, EGL_NONE };
                const EGLint version[] { EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE };
                if (eglChooseConfig(display, attributes, &format, 1, &count) && count &&
                    eglBindAPI(EGL_OPENGL_ES_API)) {
                    surface = eglCreatePbufferSurface(display, format, size);
                    context = eglCreateContext(display, format, EGL_NO_CONTEXT, version);
                }
                eglBindAPI(previousApi);
                if (surface == EGL_NO_SURFACE || context == EGL_NO_CONTEXT) {
                    close();
                    throw std::runtime_error("Kit2D: offscreen OpenGL ES 3.0 creation failed");
                }
            }
            ~Context() override {
                close();
            }
            State bind() override {
                State state { { eglGetCurrentDisplay(), eglGetCurrentContext(),
                                  eglGetCurrentSurface(EGL_DRAW), eglGetCurrentSurface(EGL_READ) },
                    eglQueryAPI() };
                if (!eglBindAPI(EGL_OPENGL_ES_API) ||
                    !eglMakeCurrent(display, surface, surface, context)) {
                    eglBindAPI(state.api);
                    throw std::runtime_error("Kit2D: cannot bind the offscreen EGL context");
                }
                return state;
            }
            void restore(const State& state) noexcept override {
                if (!eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT) ||
                    !eglBindAPI(state.api)) {
                    logError("Kit2D: could not release the offscreen EGL context");
                    return;
                }
                auto previousDisplay =
                    state.handles[0] ? static_cast<EGLDisplay>(state.handles[0]) : display;
                if (state.handles[1] &&
                    !eglMakeCurrent(
                        previousDisplay, static_cast<EGLSurface>(state.handles[2]),
                        static_cast<EGLSurface>(state.handles[3]),
                        static_cast<EGLContext>(state.handles[1])
                    ))
                    logError("Kit2D: could not restore the previous EGL context");
            }
            OffscreenGlContext::Proc getProcAddress(const char* name) const override {
                auto proc = reinterpret_cast<OffscreenGlContext::Proc>(eglGetProcAddress(name));
                return proc ? proc
                            : reinterpret_cast<OffscreenGlContext::Proc>(dlsym(RTLD_DEFAULT, name));
            }
        };
    }
    std::unique_ptr<NativeGlContext> createOffscreenGlContext(const GlContextConfig& config) {
        return std::make_unique<Context>(config);
    }
}
