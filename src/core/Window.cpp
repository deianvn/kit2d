#include "../../include/kit2d/core/Window.hpp"
#include "../../include/kit2d/core/Err.hpp"
#include "../../include/kit2d/core/SDL2.hpp"
#include "Context.hpp"

#include <optional>

namespace {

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

}

namespace kit2d {

    Window::Window(
        const char* title,
        int x,
        int y,
        int width,
        int height,
        Uint32 flags
    ) {

        sdlWindow = SDL_CreateWindow(title, x, y, width, height, flags);

        if (sdlWindow == nullptr) {
            throw Err {};
        }
        sdlRenderer = SDL_CreateRenderer(sdlWindow, -1, SDL_RENDERER_ACCELERATED);
        if (sdlRenderer == nullptr) {
            throw Err {};
        }
        Context::handle = sdlRenderer;
        for (int index = 0; index < SDL_NumJoysticks(); ++index)
            openController(index);
    }

    Window::~Window() {
        for (auto* controller : controllers) {
            if (controller)
                SDL_GameControllerClose(controller);
        }
        SDL_DestroyRenderer(sdlRenderer);
        SDL_DestroyWindow(sdlWindow);
    }

    void Window::onRender(OnRenderCallback onRenderCallback) {
        this->onRenderCallback = onRenderCallback;
    }

    void Window::onUpdate(OnUpdateCallback onUpdateCallback) {
        this->onUpdateCallback = onUpdateCallback;
    }

    Input& Window::getInput() {
        return input;
    }

    const Input& Window::getInput() const {
        return input;
    }

    Rect Window::getBounds() const {
        int x, y, w, h;
        SDL_GetWindowPosition(sdlWindow, &x, &y);
        SDL_GetWindowSize(sdlWindow, &w, &h);
        return Rect { x, y, w, h };
    }

    void Window::openController(int deviceIndex) {
        if (!SDL_IsGameController(deviceIndex))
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

    void Window::closeController(int instanceId) {
        const auto index = controllerIndex(instanceId);
        if (index == controllers.size())
            return;
        SDL_GameControllerClose(controllers[index]);
        controllers[index] = nullptr;
        input.setControllerConnected(index, false);
    }

    std::size_t Window::controllerIndex(int instanceId) const {
        for (std::size_t index = 0; index < controllers.size(); ++index) {
            auto* controller = controllers[index];
            if (controller && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(controller)) == instanceId)
                return index;
        }
        return controllers.size();
    }

    void Window::close() {
        running = false;
    }

    void Window::loop() {
        SDL_Event event;
        Graphics graphics;
        running = true;
        uint64_t currentTime = SDL_GetPerformanceCounter(), lastTime;

        while (running) {
            input.beginFrame();
            while (SDL_PollEvent(&event) != 0) {
                switch (event.type) {
                case SDL_QUIT:
                    close();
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
                    input.moveMouse(event.motion.x, event.motion.y, event.motion.xrel, event.motion.yrel);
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
                    SDL_GetWindowSize(sdlWindow, &width, &height);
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
                    openController(event.cdevice.which);
                    break;
                case SDL_CONTROLLERDEVICEREMOVED:
                    closeController(event.cdevice.which);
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
            lastTime = currentTime;
            currentTime = SDL_GetPerformanceCounter();
            if (onUpdateCallback != nullptr) {
                onUpdateCallback(
                    static_cast<float>(currentTime - lastTime) / SDL_GetPerformanceFrequency()
                );
            }
            if (!running)
                break;
            if (onRenderCallback != nullptr) {
                onRenderCallback(graphics);
            }
        }
    }

}
