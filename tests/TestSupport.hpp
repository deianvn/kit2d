#ifndef KIT2D_TEST_SUPPORT_HPP
#define KIT2D_TEST_SUPPORT_HPP

#include "kit2d/core.hpp"
#include "../src/core/Context.hpp"
#include "../src/platform/sdl/SdlRenderDevice.hpp"

#include <SDL3/SDL_main.h>
#include <memory>
#include <stdexcept>

namespace test {

    inline void check(bool condition, const char* message) {
        if (!condition)
            throw std::runtime_error { message };
    }

    template <typename Exception, typename Function> void checkThrows(Function function) {
        try {
            function();
        } catch (const Exception&) {
            return;
        }
        throw std::runtime_error { "Expected exception was not thrown" };
    }

    class RenderFixture {
        struct SDLGuard {
            SDLGuard() {
                SDL_SetMainReady();
                if (!SDL_Init(0))
                    throw kit2d::Err { SDL_GetError() };
            }
            ~SDLGuard() {
                kit2d::Context::handle = nullptr;
                SDL_Quit();
            }
        } guard;

    public:
        RenderFixture(int width, int height) {
            surface.reset(SDL_CreateSurface(width, height, SDL_PIXELFORMAT_RGBA32));
            if (!surface)
                throw kit2d::Err { SDL_GetError() };
            device = std::make_unique<kit2d::platform::SdlRenderDevice>(
                SDL_CreateSoftwareRenderer(surface.get())
            );
            kit2d::Context::handle = device.get();
            clear();
        }

        void clear(
            Uint8 r = 0,
            Uint8 g = 0,
            Uint8 b = 0,
            Uint8 a = 255
        ) {
            graphics.setColor(r, g, b, a);
            graphics.clear();
        }

        SDL_Color pixel(int x, int y) const {
            const SDL_Rect rect { x, y, 1, 1 };
            const std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> sample {
                SDL_RenderReadPixels(device->nativeRenderer(), &rect), SDL_DestroySurface
            };
            SDL_Color rgba {};
            if (!sample || !SDL_ReadSurfacePixel(sample.get(), 0, 0, &rgba.r, &rgba.g, &rgba.b,
                    &rgba.a))
                throw kit2d::Err { SDL_GetError() };
            return rgba;
        }

        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> surface { nullptr,
            SDL_DestroySurface };
        std::unique_ptr<kit2d::platform::SdlRenderDevice> device;
        kit2d::Graphics graphics;
    };

}

#endif
