#include "SdlRenderDevice.hpp"
#include "kit2d/core/Err.hpp"
#include "kit2d/core/Flags.hpp"

#include <array>
#include <optional>

namespace kit2d::platform {
    namespace {

        struct FlagMapping {
            std::uint32_t portable;
            Uint32 native;
        };

        template <std::size_t size>
        Uint32 translateFlags(std::uint32_t flags, const FlagMapping (&mapping)[size]) {
            Uint32 result = 0;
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
            const FlagMapping mapping[] {
                { Flags::WINDOW_FULLSCREEN, SDL_WINDOW_FULLSCREEN },
                { Flags::WINDOW_FULLSCREEN_DESKTOP, SDL_WINDOW_FULLSCREEN_DESKTOP },
                { Flags::WINDOW_OPENGL, SDL_WINDOW_OPENGL },
                { Flags::WINDOW_SHOWN, SDL_WINDOW_SHOWN },
                { Flags::WINDOW_HIDDEN, SDL_WINDOW_HIDDEN },
                { Flags::WINDOW_BORDERLESS, SDL_WINDOW_BORDERLESS },
                { Flags::WINDOW_RESIZABLE, SDL_WINDOW_RESIZABLE },
                { Flags::WINDOW_MINIMIZED, SDL_WINDOW_MINIMIZED },
                { Flags::WINDOW_MAXIMIZED, SDL_WINDOW_MAXIMIZED },
                { Flags::WINDOW_INPUT_GRABBED, SDL_WINDOW_INPUT_GRABBED },
                { Flags::WINDOW_INPUT_FOCUS, SDL_WINDOW_INPUT_FOCUS },
                { Flags::WINDOW_MOUSE_FOCUS, SDL_WINDOW_MOUSE_FOCUS },
                { Flags::WINDOW_FOREIGN, SDL_WINDOW_FOREIGN },
                { Flags::WINDOW_ALLOW_HIGHDPI, SDL_WINDOW_ALLOW_HIGHDPI },
                { Flags::WINDOW_MOUSE_CAPTURE, SDL_WINDOW_MOUSE_CAPTURE },
                { Flags::WINDOW_ALWAYS_ON_TOP, SDL_WINDOW_ALWAYS_ON_TOP },
                { Flags::WINDOW_SKIP_TASKBAR, SDL_WINDOW_SKIP_TASKBAR },
                { Flags::WINDOW_UTILITY, SDL_WINDOW_UTILITY },
                { Flags::WINDOW_TOOLTIP, SDL_WINDOW_TOOLTIP },
                { Flags::WINDOW_POPUP_MENU, SDL_WINDOW_POPUP_MENU },
            };
            auto* window = SDL_CreateWindow(
                title, windowPosition(bounds.x), windowPosition(bounds.y),
                bounds.width, bounds.height, translateFlags(flags, mapping)
            );
            if (!window)
                throw Err { SDL_GetError() };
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
            case SDL_CONTROLLER_BUTTON_A:
                return kit2d::ControllerButton::A;
            case SDL_CONTROLLER_BUTTON_B:
                return kit2d::ControllerButton::B;
            case SDL_CONTROLLER_BUTTON_X:
                return kit2d::ControllerButton::X;
            case SDL_CONTROLLER_BUTTON_Y:
                return kit2d::ControllerButton::Y;
            case SDL_CONTROLLER_BUTTON_BACK:
                return kit2d::ControllerButton::Back;
            case SDL_CONTROLLER_BUTTON_GUIDE:
                return kit2d::ControllerButton::Guide;
            case SDL_CONTROLLER_BUTTON_START:
                return kit2d::ControllerButton::Start;
            case SDL_CONTROLLER_BUTTON_LEFTSTICK:
                return kit2d::ControllerButton::LeftStick;
            case SDL_CONTROLLER_BUTTON_RIGHTSTICK:
                return kit2d::ControllerButton::RightStick;
            case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
                return kit2d::ControllerButton::LeftShoulder;
            case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
                return kit2d::ControllerButton::RightShoulder;
            case SDL_CONTROLLER_BUTTON_DPAD_UP:
                return kit2d::ControllerButton::DPadUp;
            case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
                return kit2d::ControllerButton::DPadDown;
            case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                return kit2d::ControllerButton::DPadLeft;
            case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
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

        private:
            void openController(int deviceIndex, InputWriter& input);
            void closeController(int instanceId, InputWriter& input);
            std::size_t controllerIndex(int instanceId) const;

            std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window;
            SdlRenderDevice renderer;
            std::array<SDL_GameController*, Input::maxControllers> controllers {};
        };

        SdlDisplay::SdlDisplay(
            const char* title,
            const Rect& bounds,
            std::uint32_t flags,
            InputWriter& input
        )
            : window(createWindow(title, bounds, flags), SDL_DestroyWindow),
              renderer(SDL_CreateRenderer(window.get(), -1, SDL_RENDERER_ACCELERATED)) {
            for (int index = 0; index < SDL_NumJoysticks(); ++index)
                openController(index, input);
        }

        SdlDisplay::~SdlDisplay() {
            for (auto* controller : controllers) {
                if (controller)
                    SDL_GameControllerClose(controller);
            }
        }

        Rect SdlDisplay::getBounds() const {
            Rect bounds;
            SDL_GetWindowPosition(window.get(), &bounds.x, &bounds.y);
            SDL_GetWindowSize(window.get(), &bounds.width, &bounds.height);
            return bounds;
        }

        RenderDevice& SdlDisplay::getRenderer() {
            return renderer;
        }

        void SdlDisplay::openController(int deviceIndex, InputWriter& input) {
            if (!SDL_IsGameController(deviceIndex))
                return;
            const auto instanceId = SDL_JoystickGetDeviceInstanceID(deviceIndex);
            if (instanceId < 0 || controllerIndex(instanceId) != controllers.size())
                return;
            SDL_GameController* controller = SDL_GameControllerOpen(deviceIndex);
            if (!controller)
                return;
            for (std::size_t index = 0; index < controllers.size(); ++index) {
                if (!controllers[index]) {
                    controllers[index] = controller;
                    input.setControllerConnected(index, true);
                    return;
                }
            }
            SDL_GameControllerClose(controller);
        }

        void SdlDisplay::closeController(int instanceId, InputWriter& input) {
            const auto index = controllerIndex(instanceId);
            if (index == controllers.size())
                return;
            SDL_GameControllerClose(controllers[index]);
            controllers[index] = nullptr;
            input.setControllerConnected(index, false);
        }

        std::size_t SdlDisplay::controllerIndex(int instanceId) const {
            for (std::size_t index = 0; index < controllers.size(); ++index) {
                auto* controller = controllers[index];
                if (controller &&
                    SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(controller)) == instanceId)
                    return index;
            }
            return controllers.size();
        }

        bool SdlDisplay::pollInput(InputWriter& input) {
            SDL_Event event;
            bool keepRunning = true;
            while (SDL_PollEvent(&event) != 0) {
                switch (event.type) {
                case SDL_QUIT:
                    keepRunning = false;
                    break;
                case SDL_KEYDOWN:
                    input.setKeyPressed(
                        keyFromScancode(event.key.keysym.scancode), true, event.key.repeat != 0
                    );
                    break;
                case SDL_KEYUP:
                    input.setKeyPressed(keyFromScancode(event.key.keysym.scancode), false);
                    break;
                case SDL_MOUSEMOTION:
                    input.moveMouse(
                        event.motion.x, event.motion.y, event.motion.xrel, event.motion.yrel
                    );
                    break;
                case SDL_MOUSEBUTTONDOWN:
                case SDL_MOUSEBUTTONUP: {
                    input.moveMouse(event.button.x, event.button.y, 0, 0);
                    const auto button = mouseButtonFromSdl(event.button.button);
                    if (button)
                        input.setMousePressed(*button, event.type == SDL_MOUSEBUTTONDOWN);
                    break;
                }
                case SDL_MOUSEWHEEL:
                    input.scrollMouse(event.wheel.x, event.wheel.y);
                    break;
                case SDL_FINGERDOWN:
                case SDL_FINGERMOTION:
                case SDL_FINGERUP: {
                    int width = 0;
                    int height = 0;
                    SDL_GetWindowSize(window.get(), &width, &height);
                    const int x = static_cast<int>(event.tfinger.x * width);
                    const int y = static_cast<int>(event.tfinger.y * height);
                    const int deltaX = static_cast<int>(event.tfinger.dx * width);
                    const int deltaY = static_cast<int>(event.tfinger.dy * height);
                    if (event.type == SDL_FINGERDOWN)
                        input.touchDown(event.tfinger.fingerId, x, y);
                    else if (event.type == SDL_FINGERMOTION)
                        input.touchMove(event.tfinger.fingerId, x, y, deltaX, deltaY);
                    else
                        input.touchUp(event.tfinger.fingerId, x, y, deltaX, deltaY);
                    break;
                }
                case SDL_CONTROLLERDEVICEADDED:
                    openController(event.cdevice.which, input);
                    break;
                case SDL_CONTROLLERDEVICEREMOVED:
                    closeController(event.cdevice.which, input);
                    break;
                case SDL_CONTROLLERBUTTONDOWN:
                case SDL_CONTROLLERBUTTONUP: {
                    const auto index = controllerIndex(event.cbutton.which);
                    const auto button = controllerButtonFromSdl(event.cbutton.button);
                    if (index != controllers.size() && button) {
                        input.setControllerPressed(
                            index, *button, event.type == SDL_CONTROLLERBUTTONDOWN
                        );
                    }
                    break;
                }
                case SDL_WINDOWEVENT:
                    if (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST)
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
        const FlagMapping mapping[] {
            { Flags::INIT_TIMER, SDL_INIT_TIMER },
            { Flags::INIT_AUDIO, SDL_INIT_AUDIO },
            { Flags::INIT_VIDEO, SDL_INIT_VIDEO },
            { Flags::INIT_JOYSTICK, SDL_INIT_JOYSTICK },
            { Flags::INIT_HAPTIC, SDL_INIT_HAPTIC },
            { Flags::INIT_GAMECONTROLLER, SDL_INIT_GAMECONTROLLER },
            { Flags::INIT_EVENTS, SDL_INIT_EVENTS },
            { Flags::INIT_NOPARACHUTE, SDL_INIT_NOPARACHUTE },
        };
        SDL_SetMainReady();
        if (SDL_Init(translateFlags(flags, mapping)) != 0)
            throw Err { SDL_GetError() };
    }

    void shutdown() noexcept {
        SDL_Quit();
    }

    void delay(int milliseconds) {
        SDL_Delay(milliseconds);
    }

    double timeSeconds() {
        return static_cast<double>(SDL_GetPerformanceCounter()) / SDL_GetPerformanceFrequency();
    }

    int countDisplays() {
        return SDL_GetNumVideoDisplays();
    }

    Rect getDisplayBounds(int displayIndex) {
        SDL_Rect rect;
        if (SDL_GetDisplayBounds(displayIndex, &rect) != 0)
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
