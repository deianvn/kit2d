#include "kit2d/core/OffscreenGlContext.hpp"
#include "kit2d/core/Log.hpp"
#include "../platform/GlContextInternal.hpp"
#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <string>

namespace kit2d {
    namespace {
        // OpenGL / OpenGL ES constants kept local so this file compiles without
        // platform-specific GL headers across CGL, EAGL, EGL, and headless builds.
        constexpr unsigned kGlTexture2d = 0x0de1;
        constexpr unsigned kGlRgba = 0x1908;
        constexpr unsigned kGlRgba8 = 0x8058;
        constexpr unsigned kGlUnsignedByte = 0x1401;
        constexpr unsigned kGlNearest = 0x2600;
        constexpr unsigned kGlTextureMagFilter = 0x2800;
        constexpr unsigned kGlTextureMinFilter = 0x2801;
        constexpr unsigned kGlMaxTextureSize = 0x0d33;
        constexpr unsigned kGlTextureBinding2d = 0x8069;

        constexpr unsigned kGlFramebuffer = 0x8d40;
        constexpr unsigned kGlReadFramebuffer = 0x8ca8;
        constexpr unsigned kGlDrawFramebuffer = 0x8ca9;
        constexpr unsigned kGlDrawFramebufferBinding = 0x8ca6;
        constexpr unsigned kGlReadFramebufferBinding = 0x8caa;
        constexpr unsigned kGlFramebufferComplete = 0x8cd5;
        constexpr unsigned kGlFramebufferAttachmentObjectType = 0x8cd0;
        constexpr unsigned kGlFramebufferAttachmentObjectName = 0x8cd1;
        constexpr unsigned kGlColorAttachment0 = 0x8ce0;
        constexpr unsigned kGlDepthAttachment = 0x8d00;
        constexpr unsigned kGlStencilAttachment = 0x8d20;
        constexpr unsigned kGlDepthStencilAttachment = 0x821a;

        constexpr unsigned kGlRenderbuffer = 0x8d41;
        constexpr unsigned kGlRenderbufferBinding = 0x8ca7;
        constexpr unsigned kGlDepthComponent24 = 0x81a6;
        constexpr unsigned kGlDepth24Stencil8 = 0x88f0;

        constexpr unsigned kGlPixelPackBuffer = 0x88eb;
        constexpr unsigned kGlPixelPackBufferBinding = 0x88ed;
        constexpr unsigned kGlPackRowLength = 0x0d02;
        constexpr unsigned kGlPackSkipRows = 0x0d03;
        constexpr unsigned kGlPackSkipPixels = 0x0d04;
        constexpr unsigned kGlPackAlignment = 0x0d05;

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
            const auto binding = integer(
                target == kGlReadFramebuffer ? kGlReadFramebufferBinding : kGlDrawFramebufferBinding
            );
            std::ostringstream text;
            text << binding << " status=0x" << std::hex << checkFramebuffer(target);
            if (binding) {
                for (const auto attachment :
                     { kGlColorAttachment0, kGlDepthAttachment, kGlStencilAttachment }) {
                    int type {}, name {};
                    getAttachment(target, attachment, kGlFramebufferAttachmentObjectType, &type);
                    if (type)
                        getAttachment(
                            target, attachment, kGlFramebufferAttachmentObjectName, &name
                        );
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
        const auto limit = static_cast<unsigned>(gl.integer(kGlMaxTextureSize));
        if (!width || !height || width > limit || height > limit ||
            std::uint64_t(width) * height > 16 * 1024 * 1024)
            throw std::runtime_error("Kit2D: unsupported offscreen framebuffer dimensions");
        const int oldDraw = gl.integer(kGlDrawFramebufferBinding);
        const int oldRead = gl.integer(kGlReadFramebufferBinding);
        const int oldTexture = gl.integer(kGlTextureBinding2d);
        const int oldRenderbuffer = gl.integer(kGlRenderbufferBinding);
        if (!gl.fbo)
            gl.generateFramebuffer(1, &gl.fbo);
        if (!gl.color)
            gl.generateTexture(1, &gl.color);
        gl.bindFramebuffer(kGlFramebuffer, gl.fbo);
        gl.bindTexture(kGlTexture2d, gl.color);
        gl.textureImage(
            kGlTexture2d, 0, kGlRgba8, width, height, 0, kGlRgba, kGlUnsignedByte, nullptr
        );
        gl.textureParameter(kGlTexture2d, kGlTextureMinFilter, kGlNearest);
        gl.textureParameter(kGlTexture2d, kGlTextureMagFilter, kGlNearest);
        gl.attachTexture(kGlFramebuffer, kGlColorAttachment0, kGlTexture2d, gl.color, 0);
        if (gl.config.depth || gl.config.stencil) {
            if (!gl.depth)
                gl.generateRenderbuffer(1, &gl.depth);
            gl.bindRenderbuffer(kGlRenderbuffer, gl.depth);
            gl.renderbufferStorage(
                kGlRenderbuffer,
                gl.config.stencil ? kGlDepth24Stencil8 : kGlDepthComponent24,
                width, height
            );
            gl.attachRenderbuffer(
                kGlFramebuffer,
                gl.config.stencil ? kGlDepthStencilAttachment : kGlDepthAttachment,
                kGlRenderbuffer, gl.depth
            );
        }
        const bool complete = gl.checkFramebuffer(kGlFramebuffer) == kGlFramebufferComplete;
        gl.bindTexture(kGlTexture2d, oldTexture);
        gl.bindRenderbuffer(kGlRenderbuffer, oldRenderbuffer);
        gl.bindFramebuffer(kGlDrawFramebuffer, oldDraw);
        gl.bindFramebuffer(kGlReadFramebuffer, oldRead);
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
            const auto draw = gl.describeFramebuffer(kGlDrawFramebuffer);
            const auto read = gl.describeFramebuffer(kGlReadFramebuffer);
            const auto oldRead = gl.integer(kGlReadFramebufferBinding);
            gl.bindFramebuffer(kGlReadFramebuffer, gl.fbo);
            const auto host = gl.describeFramebuffer(kGlReadFramebuffer);
            gl.bindFramebuffer(kGlReadFramebuffer, oldRead);
            throw std::runtime_error(
                "Kit2D: OpenGL error before frame capture: " + std::to_string(precedingError) +
                "; draw FBO " + draw + "; read FBO " + read + "; host FBO " + host
            );
        }
        std::vector<std::uint8_t> pixels(std::size_t(width) * height * 4);
        const int oldRead = gl.integer(kGlReadFramebufferBinding);
        const int oldBuffer = gl.integer(kGlPixelPackBufferBinding);
        constexpr unsigned packKeys[] {
            kGlPackAlignment, kGlPackRowLength, kGlPackSkipRows, kGlPackSkipPixels
        };
        int previous[4] {};
        for (int i = 0; i < 4; ++i) {
            previous[i] = gl.integer(packKeys[i]);
            gl.pixelStore(packKeys[i], i == 0 ? 1 : 0);
        }
        gl.bindBuffer(kGlPixelPackBuffer, 0);
        gl.bindFramebuffer(kGlReadFramebuffer, gl.fbo);
        gl.readPixels(0, 0, width, height, kGlRgba, kGlUnsignedByte, pixels.data());
        const auto error = gl.getError();
        gl.bindFramebuffer(kGlReadFramebuffer, oldRead);
        gl.bindBuffer(kGlPixelPackBuffer, oldBuffer);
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
