#include "SdlRenderDevice.hpp"
#include "kit2d/core/Err.hpp"
#include "kit2d/core/Flags.hpp"

#include <SDL3/SDL_main.h>

#include <array>
#include <atomic>
#include <optional>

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

        kit2d::Key keyFromScancode(SDL_Scancode scancode) {
            if (scancode >= SDL_SCANCODE_A && scancode <= SDL_SCANCODE_Z) {
                return static_cast<kit2d::Key>(
                    static_cast<int>(kit2d::Key::A) + scancode - SDL_SCANCODE_A
                );
            }
            if (scancode >= SDL_SCANCODE_1 && scancode <= SDL_SCANCODE_9) {
                return static_cast<kit2d::Key>(
                    static_cast<int>(kit2d::Key::Num1) + scancode - SDL_SCANCODE_1
                );
            }
            if (scancode == SDL_SCANCODE_0)
                return kit2d::Key::Num0;
            if (scancode >= SDL_SCANCODE_F1 && scancode <= SDL_SCANCODE_F12) {
                return static_cast<kit2d::Key>(
                    static_cast<int>(kit2d::Key::F1) + scancode - SDL_SCANCODE_F1
                );
            }
            switch (scancode) {
            case SDL_SCANCODE_LEFT:
                return kit2d::Key::Left;
            case SDL_SCANCODE_RIGHT:
                return kit2d::Key::Right;
            case SDL_SCANCODE_UP:
                return kit2d::Key::Up;
            case SDL_SCANCODE_DOWN:
                return kit2d::Key::Down;
            case SDL_SCANCODE_SPACE:
                return kit2d::Key::Space;
            case SDL_SCANCODE_RETURN:
                return kit2d::Key::Enter;
            case SDL_SCANCODE_ESCAPE:
                return kit2d::Key::Escape;
            case SDL_SCANCODE_TAB:
                return kit2d::Key::Tab;
            case SDL_SCANCODE_BACKSPACE:
                return kit2d::Key::Backspace;
            case SDL_SCANCODE_LSHIFT:
                return kit2d::Key::ShiftLeft;
            case SDL_SCANCODE_RSHIFT:
                return kit2d::Key::ShiftRight;
            case SDL_SCANCODE_LCTRL:
                return kit2d::Key::ControlLeft;
            case SDL_SCANCODE_RCTRL:
                return kit2d::Key::ControlRight;
            case SDL_SCANCODE_LALT:
                return kit2d::Key::AltLeft;
            case SDL_SCANCODE_RALT:
                return kit2d::Key::AltRight;
            default:
                return kit2d::Key::Unknown;
            }
        }

        std::optional<kit2d::MouseButton> mouseButtonFromSdl(Uint8 button) {
            switch (button) {
            case SDL_BUTTON_LEFT:
                return kit2d::MouseButton::Primary;
            case SDL_BUTTON_RIGHT:
                return kit2d::MouseButton::Secondary;
            case SDL_BUTTON_MIDDLE:
                return kit2d::MouseButton::Middle;
            default:
                return std::nullopt;
            }
        }

        std::optional<kit2d::ControllerButton> controllerButtonFromSdl(Uint8 button) {
            switch (button) {
            case SDL_GAMEPAD_BUTTON_SOUTH:
                return kit2d::ControllerButton::A;
            case SDL_GAMEPAD_BUTTON_EAST:
                return kit2d::ControllerButton::B;
            case SDL_GAMEPAD_BUTTON_WEST:
                return kit2d::ControllerButton::X;
            case SDL_GAMEPAD_BUTTON_NORTH:
                return kit2d::ControllerButton::Y;
            case SDL_GAMEPAD_BUTTON_BACK:
                return kit2d::ControllerButton::Back;
            case SDL_GAMEPAD_BUTTON_GUIDE:
                return kit2d::ControllerButton::Guide;
            case SDL_GAMEPAD_BUTTON_START:
                return kit2d::ControllerButton::Start;
            case SDL_GAMEPAD_BUTTON_LEFT_STICK:
                return kit2d::ControllerButton::LeftStick;
            case SDL_GAMEPAD_BUTTON_RIGHT_STICK:
                return kit2d::ControllerButton::RightStick;
            case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:
                return kit2d::ControllerButton::LeftShoulder;
            case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER:
                return kit2d::ControllerButton::RightShoulder;
            case SDL_GAMEPAD_BUTTON_DPAD_UP:
                return kit2d::ControllerButton::DPadUp;
            case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
                return kit2d::ControllerButton::DPadDown;
            case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
                return kit2d::ControllerButton::DPadLeft;
            case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
                return kit2d::ControllerButton::DPadRight;
            default:
                return std::nullopt;
            }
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

        private:
            static bool SDLCALL watchActivity(void* userdata, SDL_Event* event);
            std::atomic<DisplayActivity> appActivity { DisplayActivity::Active };
            void openController(SDL_JoystickID instanceId, InputWriter& input);
            void closeController(SDL_JoystickID instanceId, InputWriter& input);
            std::size_t controllerIndex(SDL_JoystickID instanceId) const;

            std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window;
            SdlRenderDevice renderer;
            std::array<SDL_Gamepad*, Input::maxControllers> controllers {};
        };

        SdlDisplay::SdlDisplay(
            const char* title,
            const Rect& bounds,
            std::uint32_t flags,
            InputWriter& input
        )
            : window(createWindow(title, bounds, flags), SDL_DestroyWindow),
              renderer(SDL_CreateRenderer(window.get(), nullptr)) {
            if (!SDL_AddEventWatch(watchActivity, this))
                throw Err { SDL_GetError() };
            int count = 0;
            const std::unique_ptr<SDL_JoystickID, decltype(&SDL_free)> gamepads {
                SDL_GetGamepads(&count), SDL_free
            };
            for (int index = 0; index < count; ++index)
                openController(gamepads.get()[index], input);
        }

        SdlDisplay::~SdlDisplay() {
            SDL_RemoveEventWatch(watchActivity, this);
            for (auto* controller : controllers) {
                if (controller)
                    SDL_CloseGamepad(controller);
            }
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

        void SdlDisplay::openController(SDL_JoystickID instanceId, InputWriter& input) {
            if (controllerIndex(instanceId) != controllers.size())
                return;
            auto* controller = SDL_OpenGamepad(instanceId);
            if (!controller)
                return;
            for (std::size_t index = 0; index < controllers.size(); ++index) {
                if (!controllers[index]) {
                    controllers[index] = controller;
                    input.setControllerConnected(index, true);
                    return;
                }
            }
            SDL_CloseGamepad(controller);
        }

        void SdlDisplay::closeController(SDL_JoystickID instanceId, InputWriter& input) {
            const auto index = controllerIndex(instanceId);
            if (index == controllers.size())
                return;
            SDL_CloseGamepad(controllers[index]);
            controllers[index] = nullptr;
            input.setControllerConnected(index, false);
        }

        std::size_t SdlDisplay::controllerIndex(SDL_JoystickID instanceId) const {
            for (std::size_t index = 0; index < controllers.size(); ++index) {
                auto* controller = controllers[index];
                if (controller && SDL_GetGamepadID(controller) == instanceId)
                    return index;
            }
            return controllers.size();
        }

        bool SdlDisplay::pollInput(InputWriter& input) {
            SDL_Event event;
            bool keepRunning = true;
            while (SDL_PollEvent(&event)) {
                switch (event.type) {
                case SDL_EVENT_QUIT:
                    keepRunning = false;
                    break;
                case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                    if (event.window.windowID == SDL_GetWindowID(window.get()))
                        keepRunning = false;
                    break;
                case SDL_EVENT_KEY_DOWN:
                case SDL_EVENT_KEY_UP:
                    input.setKeyPressed(keyFromScancode(event.key.scancode),
                        event.type == SDL_EVENT_KEY_DOWN, event.key.repeat);
                    break;
                case SDL_EVENT_MOUSE_MOTION:
                    input.moveMouse(static_cast<int>(event.motion.x), static_cast<int>(event.motion.y),
                        static_cast<int>(event.motion.xrel), static_cast<int>(event.motion.yrel));
                    break;
                case SDL_EVENT_MOUSE_BUTTON_DOWN:
                case SDL_EVENT_MOUSE_BUTTON_UP: {
                    input.moveMouse(static_cast<int>(event.button.x),
                        static_cast<int>(event.button.y), 0, 0);
                    const auto button = mouseButtonFromSdl(event.button.button);
                    if (button)
                        input.setMousePressed(*button, event.type == SDL_EVENT_MOUSE_BUTTON_DOWN);
                    break;
                }
                case SDL_EVENT_MOUSE_WHEEL:
                    input.scrollMouse(event.wheel.integer_x, event.wheel.integer_y);
                    break;
                case SDL_EVENT_FINGER_DOWN:
                case SDL_EVENT_FINGER_MOTION:
                case SDL_EVENT_FINGER_UP:
                case SDL_EVENT_FINGER_CANCELED: {
                    int width = 0;
                    int height = 0;
                    SDL_GetWindowSize(window.get(), &width, &height);
                    const int x = static_cast<int>(event.tfinger.x * width);
                    const int y = static_cast<int>(event.tfinger.y * height);
                    const int deltaX = static_cast<int>(event.tfinger.dx * width);
                    const int deltaY = static_cast<int>(event.tfinger.dy * height);
                    if (event.type == SDL_EVENT_FINGER_DOWN)
                        input.touchDown(event.tfinger.fingerID, x, y);
                    else if (event.type == SDL_EVENT_FINGER_MOTION)
                        input.touchMove(event.tfinger.fingerID, x, y, deltaX, deltaY);
                    else if (event.type == SDL_EVENT_FINGER_CANCELED)
                        input.touchCancel(event.tfinger.fingerID, x, y, deltaX, deltaY);
                    else
                        input.touchUp(event.tfinger.fingerID, x, y, deltaX, deltaY);
                    break;
                }
                case SDL_EVENT_GAMEPAD_ADDED:
                    openController(event.gdevice.which, input);
                    break;
                case SDL_EVENT_GAMEPAD_REMOVED:
                    closeController(event.gdevice.which, input);
                    break;
                case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
                case SDL_EVENT_GAMEPAD_BUTTON_UP: {
                    const auto index = controllerIndex(event.gbutton.which);
                    const auto button = controllerButtonFromSdl(event.gbutton.button);
                    if (index != controllers.size() && button) {
                        input.setControllerPressed(
                            index, *button, event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN
                        );
                    }
                    break;
                }
                case SDL_EVENT_WINDOW_FOCUS_LOST:
                    if (event.window.windowID == SDL_GetWindowID(window.get()))
                        input.reset();
                    break;
                default:
                    break;
                }
            }
            return keepRunning;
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
