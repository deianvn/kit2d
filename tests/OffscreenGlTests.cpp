#include "kit2d/core/OffscreenGlContext.hpp"
#include <iostream>
#include <stdexcept>
#include <thread>

namespace {
    void require(bool value, const char* message) {
        if (!value)
            throw std::runtime_error(message);
    }
    template <class T> T proc(kit2d::OffscreenGlContext& context, const char* name) {
        auto address = context.getProcAddress(name);
        require(address != nullptr, name);
        return reinterpret_cast<T>(address);
    }
    void clear(
        kit2d::OffscreenGlContext& context,
        float red,
        float green,
        float blue
    ) {
        proc<void (*)(unsigned, unsigned)>(context, "glBindFramebuffer")(
            0x8d40, context.framebuffer()
        );
        proc<void (*)(float, float, float, float)>(context, "glClearColor")(red, green, blue, 1);
        proc<void (*)(unsigned)>(context, "glClear")(0x4000);
    }
}

int main() {
    try {
        kit2d::GlContextConfig config;
#if !defined(__APPLE__) || defined(__ENVIRONMENT_TV_OS_VERSION_MIN_REQUIRED__) ||                  \
    defined(__ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__)
        config.api = kit2d::GlApi::Embedded;
        config.minor = 0;
#endif
        kit2d::OffscreenGlContext first(config), second(config);
        {
            kit2d::OffscreenGlContext::Binding binding(first);
            first.setFramebufferSize(8, 4);
            clear(first, 1, 0, 0);
            {
                kit2d::OffscreenGlContext::Binding other(second);
                second.setFramebufferSize(8, 4);
                clear(second, 0, 0, 1);
                require(second.readRgba(8, 4, false)[2] == 255, "Second context renders blue");
            }
            require(first.readRgba(8, 4, false)[0] == 255, "Nested binding restores first context");
            proc<void (*)(unsigned)>(first, "glEnable")(0x0c11);
            proc<void (*)(int, int, int, int)>(first, "glScissor")(0, 0, 8, 2);
            clear(first, 0, 1, 0);
            proc<void (*)(unsigned)>(first, "glDisable")(0x0c11);
            const auto native = first.readRgba(8, 4, false);
            const auto flipped = first.readRgba(8, 4, true);
            require(
                native[1] == 255 && flipped[0] == 255 && flipped[1] == 0,
                "Readback preserves colors and honors bottom-left orientation"
            );
            const auto framebuffer = first.framebuffer();
            first.setFramebufferSize(4, 8);
            require(
                framebuffer == first.framebuffer(), "Resizing preserves the framebuffer identity"
            );
            clear(first, 1, 0, 0);
            bool rejected = false;
            try {
                first.readRgba(5, 8, false);
            } catch (const std::runtime_error&) {
                rejected = true;
            }
            require(rejected, "Oversized readback is rejected");
        }
        bool migrated = false;
        std::thread worker([&] {
            kit2d::OffscreenGlContext::Binding binding(first);
            clear(first, 0, 0, 1);
            migrated = first.readRgba(4, 8, false)[2] == 255;
        });
        worker.join();
        require(migrated, "An unbound context can move to the emulation thread");
        std::cout << "Offscreen GPU framebuffer, orientation, resize and thread tests passed\n";
        return 0;
    } catch (const std::runtime_error& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
