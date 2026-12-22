#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <vector>

namespace kit2d {
    enum class GlApi { Core, Embedded };

    struct GlContextConfig {
        GlApi api { GlApi::Core };
        int major { 3 }, minor { 3 };
        bool depth { true }, stencil { false };
    };

    // Independent offscreen GPU context. No window or renderer state is shared.
    // Serialize all access; destroy it before shutting down the application's graphics.
    class OffscreenGlContext {
    public:
        using Proc = void (*)();
        explicit OffscreenGlContext(const GlContextConfig& config);
        ~OffscreenGlContext();
        OffscreenGlContext(const OffscreenGlContext&) = delete;
        OffscreenGlContext& operator=(const OffscreenGlContext&) = delete;

        // Bindings can move between threads only after the previous binding ends.
        // The previous native context is restored on leaving the scope.
        class Binding {
        public:
            explicit Binding(OffscreenGlContext& context);
            ~Binding();
            Binding(const Binding&) = delete;
            Binding& operator=(const Binding&) = delete;

        private:
            OffscreenGlContext& owner;
            std::array<void*, 4> previous {};
            unsigned previousApi {};
        };

        // The following methods require a live Binding on the calling thread.
        Proc getProcAddress(const char* name) const;
        void setFramebufferSize(unsigned width, unsigned height);
        std::uintptr_t framebuffer() const noexcept;
        std::vector<std::uint8_t> readRgba(
            unsigned width,
            unsigned height,
            bool bottomLeftOrigin
        );

    private:
        struct Impl;
        std::unique_ptr<Impl> impl;
    };
}
