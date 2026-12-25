#include "SdlRenderDevice.hpp"
#include "SdlEvents.hpp"
#include "kit2d/core/Err.hpp"
#include "kit2d/core/Flags.hpp"

#include <SDL3/SDL_main.h>

#include <atomic>

namespace kit2d::platform {
    namespace {

        template <typename NativeFlags>
        struct FlagMapping {
            std::uint32_t portable;
            NativeFlags native;
        };

        template <typename NativeFlags, std::size_t size>
        NativeFlags translateFlags(std::uint32_t flags, const FlagMapping<NativeFlags> (&mapping)[size]) {
            NativeFlags result = 0;
            for (const auto& entry : mapping) {
                if (flags & entry.portable)
                    result |= entry.native;
            }
            return result;
        }

        int windowPosition(int position) {
            if (position == Flags::WINDOWPOS_CENTERED)
                return SDL_WINDOWPOS_CENTERED;
            if (position == Flags::WINDOWPOS_UNDEFINED)
                return SDL_WINDOWPOS_UNDEFINED;
            return position;
        }

        SDL_Window* createWindow(
            const char* title,
            const Rect& bounds,
            std::uint32_t flags
        ) {
            const FlagMapping<SDL_WindowFlags> mapping[] {
                { Flags::WINDOW_FULLSCREEN, SDL_WINDOW_FULLSCREEN },
                { Flags::WINDOW_FULLSCREEN_DESKTOP, SDL_WINDOW_FULLSCREEN },
                { Flags::WINDOW_OPENGL, SDL_WINDOW_OPENGL },
                { Flags::WINDOW_HIDDEN, SDL_WINDOW_HIDDEN },
                { Flags::WINDOW_BORDERLESS, SDL_WINDOW_BORDERLESS },
                { Flags::WINDOW_RESIZABLE, SDL_WINDOW_RESIZABLE },
                { Flags::WINDOW_MINIMIZED, SDL_WINDOW_MINIMIZED },
                { Flags::WINDOW_MAXIMIZED, SDL_WINDOW_MAXIMIZED },
                { Flags::WINDOW_INPUT_GRABBED, SDL_WINDOW_MOUSE_GRABBED },
                { Flags::WINDOW_INPUT_FOCUS, SDL_WINDOW_INPUT_FOCUS },
                { Flags::WINDOW_MOUSE_FOCUS, SDL_WINDOW_MOUSE_FOCUS },
                { Flags::WINDOW_FOREIGN, SDL_WINDOW_EXTERNAL },
                { Flags::WINDOW_ALLOW_HIGHDPI, SDL_WINDOW_HIGH_PIXEL_DENSITY },
                { Flags::WINDOW_MOUSE_CAPTURE, SDL_WINDOW_MOUSE_CAPTURE },
                { Flags::WINDOW_ALWAYS_ON_TOP, SDL_WINDOW_ALWAYS_ON_TOP },
                { Flags::WINDOW_SKIP_TASKBAR, SDL_WINDOW_UTILITY },
                { Flags::WINDOW_UTILITY, SDL_WINDOW_UTILITY },
                // Kit2D creates top-level windows. SDL3's popup window types require a parent.
                { Flags::WINDOW_TOOLTIP, SDL_WINDOW_BORDERLESS | SDL_WINDOW_ALWAYS_ON_TOP },
                { Flags::WINDOW_POPUP_MENU, SDL_WINDOW_BORDERLESS | SDL_WINDOW_ALWAYS_ON_TOP },
                { Flags::WINDOW_TRANSPARENT, SDL_WINDOW_TRANSPARENT },
            };
            const auto properties = SDL_CreateProperties();
            if (!properties)
                throw Err { SDL_GetError() };
            const bool configured =
                SDL_SetStringProperty(properties, SDL_PROP_WINDOW_CREATE_TITLE_STRING, title) &&
                SDL_SetNumberProperty(properties, SDL_PROP_WINDOW_CREATE_X_NUMBER,
                    windowPosition(bounds.x)) &&
                SDL_SetNumberProperty(properties, SDL_PROP_WINDOW_CREATE_Y_NUMBER,
                    windowPosition(bounds.y)) &&
                SDL_SetNumberProperty(properties, SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER, bounds.width) &&
                SDL_SetNumberProperty(properties, SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER, bounds.height) &&
                SDL_SetNumberProperty(properties, SDL_PROP_WINDOW_CREATE_FLAGS_NUMBER,
                    translateFlags(flags, mapping));
            auto* window = configured ? SDL_CreateWindowWithProperties(properties) : nullptr;
            SDL_DestroyProperties(properties);
            if (!window)
                throw Err { SDL_GetError() };

            if ((flags & Flags::WINDOW_FULLSCREEN) && !(flags & Flags::WINDOW_FULLSCREEN_DESKTOP)) {
                SDL_DisplayMode mode;
                const bool highDpi = (flags & Flags::WINDOW_ALLOW_HIGHDPI) != 0;
                if (SDL_GetClosestFullscreenDisplayMode(SDL_GetDisplayForWindow(window),
                        bounds.width, bounds.height, 0.0f, highDpi, &mode))
                    SDL_SetWindowFullscreenMode(window, &mode);
            }
            return window;
        }

        class SdlDisplay final : public Display {
        public:
            SdlDisplay(
                const char* title,
                const Rect& bounds,
                std::uint32_t flags,
                InputWriter& input
            );
            ~SdlDisplay() override;

            Rect getBounds() const override;
            RenderDevice& getRenderer() override;
            bool pollInput(InputWriter& input) override;
            DisplayActivity takeActivity() override;
            std::vector<ControllerInfo> controllers() const override { return events.devices(); }
            void setFullscreen(bool enabled) override {
                if (!SDL_SetWindowFullscreen(window.get(), enabled)) throw Err { SDL_GetError() };
            }

        private:
            static bool SDLCALL watchActivity(void* userdata, SDL_Event* event);
            std::atomic<DisplayActivity> appActivity { DisplayActivity::Active };
            std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window;
            SdlRenderDevice renderer;
            SdlEvents events;
        };

        SdlDisplay::SdlDisplay(
            const char* title,
            const Rect& bounds,
            std::uint32_t flags,
            InputWriter& input
        )
            : window(createWindow(title, bounds, flags), SDL_DestroyWindow),
              renderer(SDL_CreateRenderer(window.get(), nullptr)),
              events(window.get(), renderer.nativeRenderer(), input) {
            if (flags & Flags::WINDOW_UI) {
                if (!SDL_SetRenderDrawBlendMode(renderer.nativeRenderer(), SDL_BLENDMODE_BLEND))
                    throw Err { SDL_GetError() };
                // Some software and offscreen renderers do not offer VSync.
                if (!SDL_SetRenderVSync(renderer.nativeRenderer(), 1))
                    SDL_LogDebug(SDL_LOG_CATEGORY_RENDER, "VSync unavailable: %s", SDL_GetError());
            }
            if (!SDL_AddEventWatch(watchActivity, this))
                throw Err { SDL_GetError() };
        }

        SdlDisplay::~SdlDisplay() {
            SDL_RemoveEventWatch(watchActivity, this);
        }

        bool SDLCALL SdlDisplay::watchActivity(void* userdata, SDL_Event* event) {
            // Mobile lifecycle events can arrive while the game loop is suspended.
            auto& activity = static_cast<SdlDisplay*>(userdata)->appActivity;
            switch (event->type) {
            case SDL_EVENT_WILL_ENTER_BACKGROUND:
            case SDL_EVENT_DID_ENTER_BACKGROUND:
                activity.store(DisplayActivity::Suspended);
                break;
            case SDL_EVENT_DID_ENTER_FOREGROUND:
                activity.store(DisplayActivity::Resumed);
                break;
            default:
                break;
            }
            return true;
        }

        DisplayActivity SdlDisplay::takeActivity() {
            if (SDL_GetWindowFlags(window.get()) & SDL_WINDOW_MINIMIZED)
                return DisplayActivity::Suspended;
            auto expected = DisplayActivity::Resumed;
            if (appActivity.compare_exchange_strong(expected, DisplayActivity::Active))
                return DisplayActivity::Resumed;
            return expected;
        }

        Rect SdlDisplay::getBounds() const {
            Rect bounds {};
            SDL_GetWindowPosition(window.get(), &bounds.x, &bounds.y);
            SDL_GetWindowSize(window.get(), &bounds.width, &bounds.height);
            return bounds;
        }

        RenderDevice& SdlDisplay::getRenderer() {
            return renderer;
        }

        bool SdlDisplay::pollInput(InputWriter& input) {
            return events.poll(input);
        }

    }

    void initialize(std::uint32_t flags) {
        const FlagMapping<SDL_InitFlags> mapping[] {
            { Flags::INIT_AUDIO, SDL_INIT_AUDIO },
            { Flags::INIT_VIDEO, SDL_INIT_VIDEO },
            { Flags::INIT_JOYSTICK, SDL_INIT_JOYSTICK },
            { Flags::INIT_HAPTIC, SDL_INIT_HAPTIC },
            { Flags::INIT_GAMECONTROLLER, SDL_INIT_GAMEPAD },
            { Flags::INIT_EVENTS, SDL_INIT_EVENTS },
        };
        SDL_SetMainReady();
        if (flags & Flags::INIT_BACKGROUND_GAMEPADS) {
            SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "1");
#ifdef SDL_HINT_JOYSTICK_HIDAPI_8BITDO
            SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_8BITDO, "1");
#endif
            SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS4, "1");
            SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_SWITCH, "1");
            SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_XBOX, "1");
            SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
        }
        if (!SDL_Init(translateFlags(flags, mapping)))
            throw Err { SDL_GetError() };
    }

    void shutdown() noexcept {
        SDL_Quit();
    }

    void delay(int milliseconds) {
        if (milliseconds > 0)
            SDL_Delay(static_cast<Uint32>(milliseconds));
    }

    double timeSeconds() {
        return static_cast<double>(SDL_GetPerformanceCounter()) / SDL_GetPerformanceFrequency();
    }

    int countDisplays() {
        int count = 0;
        SDL_free(SDL_GetDisplays(&count));
        return count;
    }

    Rect getDisplayBounds(int displayIndex) {
        int count = 0;
        const std::unique_ptr<SDL_DisplayID, decltype(&SDL_free)> displays {
            SDL_GetDisplays(&count), SDL_free
        };
        if (!displays)
            throw Err { SDL_GetError() };
        if (displayIndex < 0 || displayIndex >= count)
            throw Err { "Display index out of range" };
        SDL_Rect rect;
        if (!SDL_GetDisplayBounds(displays.get()[displayIndex], &rect))
            throw Err { SDL_GetError() };
        return { rect.x, rect.y, rect.w, rect.h };
    }

    std::unique_ptr<Display> openDisplay(
        const char* title,
        const Rect& bounds,
        std::uint32_t flags,
        InputWriter& input
    ) {
        return std::make_unique<SdlDisplay>(title, bounds, flags, input);
    }

}
