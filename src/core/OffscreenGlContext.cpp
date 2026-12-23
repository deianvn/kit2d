#include "kit2d/core/OffscreenGlContext.hpp"
#include "kit2d/core/Log.hpp"
#include "../platform/GlContextInternal.hpp"
#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <string>

namespace kit2d {
    namespace {
        constexpr unsigned framebufferTarget = 0x8d40, readTarget = 0x8ca8, drawTarget = 0x8ca9;
        constexpr unsigned textureTarget = 0x0de1, renderbufferTarget = 0x8d41;
        constexpr unsigned colorAttachment = 0x8ce0;
        template <class T> T function(const platform::NativeGlContext& context, const char* name) {
            const auto proc = context.getProcAddress(name);
            if (!proc)
                throw std::runtime_error(std::string("Kit2D: missing OpenGL function ") + name);
            return reinterpret_cast<T>(proc);
        }
    }

    struct OffscreenGlContext::Impl {
        std::unique_ptr<platform::NativeGlContext> native;
        GlContextConfig config;
        unsigned fbo {}, color {}, depth {}, width {}, height {};
        using Generate = void (*)(int, unsigned*);
        using Delete = void (*)(int, const unsigned*);
        using Bind = void (*)(unsigned, unsigned);
        using GetInteger = void (*)(unsigned, int*);
        using PixelStore = void (*)(unsigned, int);
        Generate generateFramebuffer {}, generateTexture {}, generateRenderbuffer {};
        Delete deleteFramebuffer {}, deleteTexture {}, deleteRenderbuffer {};
        Bind bindFramebuffer {}, bindTexture {}, bindRenderbuffer {}, bindBuffer {};
        GetInteger getInteger {};
        PixelStore pixelStore {};
        void (*textureImage)(
            unsigned,
            int,
            int,
            int,
            int,
            int,
            unsigned,
            unsigned,
            const void*
        ) {};
        void (*textureParameter)(
            unsigned,
            unsigned,
            int
        ) {};
        void (*attachTexture)(
            unsigned,
            unsigned,
            unsigned,
            unsigned,
            int
        ) {};
        void (*renderbufferStorage)(
            unsigned,
            unsigned,
            int,
            int
        ) {};
        void (*attachRenderbuffer)(
            unsigned,
            unsigned,
            unsigned,
            unsigned
        ) {};
        unsigned (*checkFramebuffer)(unsigned) {};
        void (*readPixels)(
            int,
            int,
            int,
            int,
            unsigned,
            unsigned,
            void*
        ) {};
        unsigned (*getError)() {};
        void (*getAttachment)(unsigned, unsigned, unsigned, int*) {};

        explicit Impl(const GlContextConfig& settings)
            : native(platform::createOffscreenGlContext(settings)), config(settings) {
        }

        void loadFunctions() {
            if (getInteger)
                return;
            generateFramebuffer = function<Generate>(*native, "glGenFramebuffers");
            generateTexture = function<Generate>(*native, "glGenTextures");
            generateRenderbuffer = function<Generate>(*native, "glGenRenderbuffers");
            deleteFramebuffer = function<Delete>(*native, "glDeleteFramebuffers");
            deleteTexture = function<Delete>(*native, "glDeleteTextures");
            deleteRenderbuffer = function<Delete>(*native, "glDeleteRenderbuffers");
            bindFramebuffer = function<Bind>(*native, "glBindFramebuffer");
            bindTexture = function<Bind>(*native, "glBindTexture");
            bindRenderbuffer = function<Bind>(*native, "glBindRenderbuffer");
            bindBuffer = function<Bind>(*native, "glBindBuffer");
            pixelStore = function<PixelStore>(*native, "glPixelStorei");
            textureImage = function<decltype(textureImage)>(*native, "glTexImage2D");
            textureParameter = function<decltype(textureParameter)>(*native, "glTexParameteri");
            attachTexture = function<decltype(attachTexture)>(*native, "glFramebufferTexture2D");
            renderbufferStorage =
                function<decltype(renderbufferStorage)>(*native, "glRenderbufferStorage");
            attachRenderbuffer =
                function<decltype(attachRenderbuffer)>(*native, "glFramebufferRenderbuffer");
            checkFramebuffer =
                function<decltype(checkFramebuffer)>(*native, "glCheckFramebufferStatus");
            readPixels = function<decltype(readPixels)>(*native, "glReadPixels");
            getError = function<decltype(getError)>(*native, "glGetError");
            getAttachment = function<decltype(getAttachment)>(
                *native, "glGetFramebufferAttachmentParameteriv"
            );
            getInteger = function<GetInteger>(*native, "glGetIntegerv");
        }
        int integer(unsigned key) const {
            int value {};
            getInteger(key, &value);
            return value;
        }
        std::string describeFramebuffer(unsigned target) const {
            const auto binding = integer(target == readTarget ? 0x8caa : 0x8ca6);
            std::ostringstream text;
            text << binding << " status=0x" << std::hex << checkFramebuffer(target);
            if (binding) {
                for (const auto attachment : { colorAttachment, 0x8d00u, 0x8d20u }) {
                    int type {}, name {};
                    getAttachment(target, attachment, 0x8cd0 /* OBJECT_TYPE */, &type);
                    if (type)
                        getAttachment(target, attachment, 0x8cd1 /* OBJECT_NAME */, &name);
                    text << " attachment=0x" << attachment << "/0x" << type << "/" << std::dec
                         << name << std::hex;
                }
            }
            return text.str();
        }
    };

    OffscreenGlContext::OffscreenGlContext(const GlContextConfig& config)
        : impl(std::make_unique<Impl>(config)) {
    }

    OffscreenGlContext::~OffscreenGlContext() {
        if (!impl->getInteger)
            return;
        try {
            Binding binding(*this);
            impl->deleteFramebuffer(1, &impl->fbo);
            impl->deleteTexture(1, &impl->color);
            impl->deleteRenderbuffer(1, &impl->depth);
        } catch (const std::runtime_error& error) {
            logError(error.what());
        }
    }

    OffscreenGlContext::Binding::Binding(OffscreenGlContext& context) : owner(context) {
        const auto state = context.impl->native->bind();
        previous = state.handles;
        previousApi = state.api;
    }
    OffscreenGlContext::Binding::~Binding() {
        owner.impl->native->restore({ previous, previousApi });
    }
    OffscreenGlContext::Proc OffscreenGlContext::getProcAddress(const char* name) const {
        return impl->native->getProcAddress(name);
    }
    std::uintptr_t OffscreenGlContext::framebuffer() const noexcept {
        return impl->fbo;
    }

    void OffscreenGlContext::setFramebufferSize(unsigned width, unsigned height) {
        auto& gl = *impl;
        if (width == gl.width && height == gl.height && gl.fbo)
            return;
        gl.loadFunctions();
        const auto limit = static_cast<unsigned>(gl.integer(0x0d33 /* MAX_TEXTURE_SIZE */));
        if (!width || !height || width > limit || height > limit ||
            std::uint64_t(width) * height > 16 * 1024 * 1024)
            throw std::runtime_error("Kit2D: unsupported offscreen framebuffer dimensions");
        const int oldDraw = gl.integer(0x8ca6), oldRead = gl.integer(0x8caa);
        const int oldTexture = gl.integer(0x8069), oldRenderbuffer = gl.integer(0x8ca7);
        if (!gl.fbo)
            gl.generateFramebuffer(1, &gl.fbo);
        if (!gl.color)
            gl.generateTexture(1, &gl.color);
        gl.bindFramebuffer(framebufferTarget, gl.fbo);
        gl.bindTexture(textureTarget, gl.color);
        gl.textureImage(
            textureTarget, 0, 0x8058 /* RGBA8 */, width, height, 0, 0x1908, 0x1401, nullptr
        );
        gl.textureParameter(textureTarget, 0x2801, 0x2600);
        gl.textureParameter(textureTarget, 0x2800, 0x2600);
        gl.attachTexture(framebufferTarget, colorAttachment, textureTarget, gl.color, 0);
        if (gl.config.depth || gl.config.stencil) {
            if (!gl.depth)
                gl.generateRenderbuffer(1, &gl.depth);
            gl.bindRenderbuffer(renderbufferTarget, gl.depth);
            gl.renderbufferStorage(
                renderbufferTarget,
                gl.config.stencil ? 0x88f0 /* DEPTH24_STENCIL8 */ : 0x81a6 /* DEPTH_COMPONENT24 */,
                width, height
            );
            gl.attachRenderbuffer(
                framebufferTarget, gl.config.stencil ? 0x821a : 0x8d00, renderbufferTarget, gl.depth
            );
        }
        const bool complete = gl.checkFramebuffer(framebufferTarget) == 0x8cd5;
        gl.bindTexture(textureTarget, oldTexture);
        gl.bindRenderbuffer(renderbufferTarget, oldRenderbuffer);
        gl.bindFramebuffer(drawTarget, oldDraw);
        gl.bindFramebuffer(readTarget, oldRead);
        if (!complete)
            throw std::runtime_error("Kit2D: offscreen framebuffer allocation failed");
        gl.width = width;
        gl.height = height;
    }

    std::vector<std::uint8_t> OffscreenGlContext::readRgba(
        unsigned width,
        unsigned height,
        bool bottomLeftOrigin
    ) {
        auto& gl = *impl;
        if (!width || !height || width > gl.width || height > gl.height)
            throw std::runtime_error("Kit2D: GPU frame exceeds its offscreen framebuffer");
        const auto precedingError = gl.getError();
        if (precedingError) {
            const auto draw = gl.describeFramebuffer(drawTarget);
            const auto read = gl.describeFramebuffer(readTarget);
            const auto oldRead = gl.integer(0x8caa);
            gl.bindFramebuffer(readTarget, gl.fbo);
            const auto host = gl.describeFramebuffer(readTarget);
            gl.bindFramebuffer(readTarget, oldRead);
            throw std::runtime_error(
                "Kit2D: core OpenGL error before frame capture: " + std::to_string(precedingError) +
                "; draw FBO " + draw + "; read FBO " + read + "; host FBO " + host
            );
        }
        std::vector<std::uint8_t> pixels(std::size_t(width) * height * 4);
        const int oldRead = gl.integer(0x8caa), oldBuffer = gl.integer(0x88ed);
        constexpr unsigned packKeys[] { 0x0d05, 0x0d02, 0x0d03, 0x0d04 };
        int previous[4] {};
        for (int i = 0; i < 4; ++i) {
            previous[i] = gl.integer(packKeys[i]);
            gl.pixelStore(packKeys[i], i == 0 ? 1 : 0);
        }
        gl.bindBuffer(0x88eb /* PIXEL_PACK_BUFFER */, 0);
        gl.bindFramebuffer(readTarget, gl.fbo);
        gl.readPixels(0, 0, width, height, 0x1908, 0x1401, pixels.data());
        const auto error = gl.getError();
        gl.bindFramebuffer(readTarget, oldRead);
        gl.bindBuffer(0x88eb, oldBuffer);
        for (int i = 0; i < 4; ++i)
            gl.pixelStore(packKeys[i], previous[i]);
        if (error)
            throw std::runtime_error(
                "Kit2D: OpenGL error during GPU frame capture: " + std::to_string(error)
            );
        const auto stride = std::size_t(width) * 4;
        if (bottomLeftOrigin)
            for (unsigned row = 0; row < height / 2; ++row)
                std::swap_ranges(
                    pixels.begin() + row * stride, pixels.begin() + (row + 1) * stride,
                    pixels.begin() + (height - row - 1) * stride
                );
        return pixels;
    }
}
