#include "GlContextInternal.hpp"
#include <stdexcept>

namespace kit2d::platform {
    std::unique_ptr<NativeGlContext> createOffscreenGlContext(const GlContextConfig&) {
        throw std::runtime_error("Kit2D: offscreen OpenGL is unavailable in this build");
    }
}
