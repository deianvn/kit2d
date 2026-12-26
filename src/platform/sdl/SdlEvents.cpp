#include "SdlEvents.hpp"
#include "SdlKeyboard.hpp"
#include "kit2d/core/Err.hpp"

namespace kit2d::platform {
    bool SdlEvents::poll(InputWriter& input) {
        SDL_Event event {};
        bool running = true;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT ||
                (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED &&
                    (!event.window.windowID || event.window.windowID == SDL_GetWindowID(window)))) {
                running = false;
            } else {
                handle(event, input);
            }
        }
        if (auto* frame = input.events()) {
            frame->focused = (SDL_GetWindowFlags(window) & SDL_WINDOW_INPUT_FOCUS) != 0;
            if (frame->focused)
                frame->verticalNavigation = controllers.verticalNavigation();
        }
        return running;
    }

    void SdlEvents::handle(const SDL_Event& event, InputWriter& input) {
        auto* frame = input.events();
        switch (event.type) {
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP:
            handleKeyboard(event.key, input);
            break;
        case SDL_EVENT_KEYBOARD_ADDED:
        case SDL_EVENT_KEYBOARD_REMOVED:
            if (frame)
                frame->controls.emplace_back(WindowEvent::KeyboardChanged);
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
            if (event.button.which != SDL_TOUCH_MOUSEID)
                mouseButton(event.button, input);
            break;
        case SDL_EVENT_MOUSE_MOTION:
            if (event.motion.which != SDL_TOUCH_MOUSEID)
                motion(event.motion, input);
            break;
        case SDL_EVENT_MOUSE_WHEEL:
            input.scrollMouse(event.wheel.integer_x, event.wheel.integer_y);
            if (frame && event.wheel.y != 0) {
                float wx = event.wheel.mouse_x;
                float wy = event.wheel.mouse_y;
                if (wx == 0.0f && wy == 0.0f) {
                    wx = lastMouseX;
                    wy = lastMouseY;
                } else {
                    toRender(wx, wy);
                }
                frame->pointerEvents.emplace_back(
                    PointerEvent { wx, wy, false, false, event.wheel.y > 0 ? 1 : -1, event.wheel.y }
                );
            }
            break;
        case SDL_EVENT_FINGER_DOWN:
        case SDL_EVENT_FINGER_MOTION:
        case SDL_EVENT_FINGER_UP:
        case SDL_EVENT_FINGER_CANCELED:
            if (event.tfinger.touchID != SDL_MOUSE_TOUCHID)
                finger(event.tfinger, input);
            break;
        case SDL_EVENT_WILL_ENTER_BACKGROUND:
        case SDL_EVENT_DID_ENTER_BACKGROUND:
            if (frame)
                frame->enteredBackground = true;
            cancel(input);
            break;
        case SDL_EVENT_WINDOW_FOCUS_LOST:
            if (!event.window.windowID || event.window.windowID == SDL_GetWindowID(window))
                cancel(input);
            break;
        case SDL_EVENT_WILL_ENTER_FOREGROUND:
        case SDL_EVENT_DID_ENTER_FOREGROUND:
        case SDL_EVENT_WINDOW_FOCUS_GAINED:
        case SDL_EVENT_WINDOW_RESTORED:
            if (frame)
                frame->enteredForeground = true;
            break;
        case SDL_EVENT_RENDER_TARGETS_RESET:
        case SDL_EVENT_RENDER_DEVICE_RESET:
            if (frame)
                frame->renderReset = true;
            break;
        default:
            controllers.handle(event, input);
            break;
        }
    }

    void SdlEvents::cancel(InputWriter& input) {
        input.reset();
        mouseHeld = false;
        pointerLeftDown = false;
        pointerRightDown = false;
        primaryFinger.reset();
        if (auto* frame = input.events()) {
            frame->controls.emplace_back(WindowEvent::FocusLost);
            frame->pointerEvents.emplace_back(TouchEvent { TouchPhase::Cancel });
        }
    }

    void SdlEvents::toRender(float& x, float& y) const {
        if (!SDL_RenderCoordinatesFromWindow(renderer, x, y, &x, &y))
            throw Err { SDL_GetError() };
    }

    void SdlEvents::motion(const SDL_MouseMotionEvent& event, InputWriter& input) {
        input.moveMouse(
            static_cast<int>(event.x), static_cast<int>(event.y), static_cast<int>(event.xrel),
            static_cast<int>(event.yrel)
        );
        auto* frame = input.events();
        if (!frame)
            return;
        float x = event.x, y = event.y;
        toRender(x, y);
        lastMouseX = x;
        lastMouseY = y;
        if (mouseHeld)
            frame->pointerEvents.emplace_back(TouchEvent { TouchPhase::Move, x, y, true });
        else
            frame->pointerEvents.emplace_back(PointerEvent { x, y });
    }

    void SdlEvents::mouseButton(const SDL_MouseButtonEvent& event, InputWriter& input) {
        const bool down = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
        input.moveMouse(static_cast<int>(event.x), static_cast<int>(event.y), 0, 0);
        MouseButton button;
        switch (event.button) {
        case SDL_BUTTON_LEFT:
            button = MouseButton::Primary;
            break;
        case SDL_BUTTON_RIGHT:
            button = MouseButton::Secondary;
            break;
        case SDL_BUTTON_MIDDLE:
            button = MouseButton::Middle;
            break;
        default:
            return;
        }
        input.setMousePressed(button, down);
        auto* frame = input.events();
        if (!frame || button == MouseButton::Middle)
            return;
        float x = event.x, y = event.y;
        toRender(x, y);
        lastMouseX = x;
        lastMouseY = y;
        const bool left = button == MouseButton::Primary;
        if (left && (down ? input.mouseMode() == MouseMode::EmulateTouch : mouseHeld)) {
            mouseHeld = down;
            frame->pointerEvents.emplace_back(
                TouchEvent { down ? TouchPhase::Down : TouchPhase::Up, x, y, true }
            );
        } else if (down) {
            if (left) pointerLeftDown = true;
            else pointerRightDown = true;
        } else {
            const bool wasDown = left ? pointerLeftDown : pointerRightDown;
            if (left) pointerLeftDown = false;
            else pointerRightDown = false;
            if (wasDown) {
                frame->pointerEvents.emplace_back(PointerEvent { x, y, left, !left });
            }
        }
    }

    void SdlEvents::finger(const SDL_TouchFingerEvent& event, InputWriter& input) {
        int width = 0, height = 0;
        if (!SDL_GetWindowSize(window, &width, &height))
            throw Err { SDL_GetError() };
        float x = event.x * width, y = event.y * height;
        const int dx = static_cast<int>(event.dx * width), dy = static_cast<int>(event.dy * height);
        const auto id = event.fingerID;
        TouchPhase phase;
        switch (event.type) {
        case SDL_EVENT_FINGER_DOWN:
            input.touchDown(id, x, y);
            phase = TouchPhase::Down;
            break;
        case SDL_EVENT_FINGER_MOTION:
            input.touchMove(id, x, y, dx, dy);
            phase = TouchPhase::Move;
            break;
        case SDL_EVENT_FINGER_CANCELED:
            input.touchCancel(id, x, y, dx, dy);
            phase = TouchPhase::Cancel;
            break;
        default:
            input.touchUp(id, x, y, dx, dy);
            phase = TouchPhase::Up;
            break;
        }
        // The snapshot retains multi-touch. The UI event stream follows one finger until released.
        auto* frame = input.events();
        if (!frame)
            return;
        if (phase == TouchPhase::Down && !primaryFinger)
            primaryFinger = id;
        if (primaryFinger != id)
            return;
        toRender(x, y);
        frame->pointerEvents.emplace_back(TouchEvent { phase, x, y });
        if (phase == TouchPhase::Up || phase == TouchPhase::Cancel)
            primaryFinger.reset();
    }
}
