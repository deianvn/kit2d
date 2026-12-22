#ifndef KIT2D_CORE_INPUT_HPP
#define KIT2D_CORE_INPUT_HPP

#include <array>
#include <cstddef>
#include <cstdint>

#include "Point.hpp"

namespace kit2d {

    enum class Key : uint8_t {
        Unknown,
        A,
        B,
        C,
        D,
        E,
        F,
        G,
        H,
        I,
        J,
        K,
        L,
        M,
        N,
        O,
        P,
        Q,
        R,
        S,
        T,
        U,
        V,
        W,
        X,
        Y,
        Z,
        Num0,
        Num1,
        Num2,
        Num3,
        Num4,
        Num5,
        Num6,
        Num7,
        Num8,
        Num9,
        Left,
        Right,
        Up,
        Down,
        Space,
        Enter,
        Escape,
        Tab,
        Backspace,
        ShiftLeft,
        ShiftRight,
        ControlLeft,
        ControlRight,
        AltLeft,
        AltRight,
        F1,
        F2,
        F3,
        F4,
        F5,
        F6,
        F7,
        F8,
        F9,
        F10,
        F11,
        F12,
        KeypadEnter,
        Select,
        Back,
        Menu,
        Equals,
        Plus,
        Minus,
        Count
    };

    enum class MouseButton : uint8_t { Primary, Secondary, Middle, Count };

    enum class ControllerButton : uint8_t {
        A,
        B,
        X,
        Y,
        Back,
        Guide,
        Start,
        LeftStick,
        RightStick,
        LeftShoulder,
        RightShoulder,
        DPadUp,
        DPadDown,
        DPadLeft,
        DPadRight,
        Misc1,
        Touchpad,
        Count
    };

    class Keyboard {
    public:
        bool isPressed(Key key) const;
        bool isJustPressed(Key key) const;
        bool isJustReleased(Key key) const;

    private:
        friend class Input;

        void beginFrame();
        void setPressed(Key key, bool pressed, bool repeated = false);
        std::array<bool, static_cast<std::size_t>(Key::Count)> pressed {};
        std::array<bool, static_cast<std::size_t>(Key::Count)> justPressed {};
        std::array<bool, static_cast<std::size_t>(Key::Count)> justReleased {};
    };

    class Mouse {
    public:
        Point position;
        Point delta;
        int scrollX { 0 };
        int scrollY { 0 };

        bool isPressed(MouseButton button) const;
        bool isJustPressed(MouseButton button) const;
        bool isJustReleased(MouseButton button) const;

    private:
        friend class Input;

        void beginFrame();
        void moveTo(int x, int y, int deltaX, int deltaY);
        void setPressed(MouseButton button, bool pressed);
        std::array<bool, static_cast<std::size_t>(MouseButton::Count)> pressed {};
        std::array<bool, static_cast<std::size_t>(MouseButton::Count)> justPressed {};
        std::array<bool, static_cast<std::size_t>(MouseButton::Count)> justReleased {};
    };

    class Touch {
    public:
        int64_t id { -1 };
        Point position;
        Point delta;
        bool active { false };
        bool justPressed { false };
        bool justReleased { false };
        bool canceled { false };
    };

    class Controller {
    public:
        bool isConnected() const;
        bool isPressed(ControllerButton button) const;
        bool isJustPressed(ControllerButton button) const;
        bool isJustReleased(ControllerButton button) const;

    private:
        friend class Input;

        void beginFrame();
        void setConnected(bool connected);
        void setPressed(ControllerButton button, bool pressed);
        bool connected { false };
        std::array<bool, static_cast<std::size_t>(ControllerButton::Count)> pressed {};
        std::array<bool, static_cast<std::size_t>(ControllerButton::Count)> justPressed {};
        std::array<bool, static_cast<std::size_t>(ControllerButton::Count)> justReleased {};
    };

    class Window;

    namespace platform {
        class InputWriter;
    }

    class Input {
    public:
        static constexpr std::size_t maxTouches { 10 };
        static constexpr std::size_t maxControllers { 4 };

        Keyboard keys;
        Mouse mouse;

        const Controller& controller(std::size_t index) const;
        bool isTouched(std::size_t index = 0) const;
        const Touch& touch(std::size_t index = 0) const;

    private:
        friend class Window;
        friend class platform::InputWriter;

        void beginFrame();
        void reset();
        void setKeyPressed(Key key, bool pressed, bool repeated = false);
        void moveMouse(int x, int y, int deltaX, int deltaY);
        void setMousePressed(MouseButton button, bool pressed);
        void scrollMouse(int x, int y);
        void touchDown(int64_t id, int x, int y);
        void touchMove(int64_t id, int x, int y, int deltaX, int deltaY);
        void touchUp(int64_t id, int x, int y, int deltaX, int deltaY, bool canceled);
        void setControllerConnected(std::size_t index, bool connected);
        void setControllerPressed(std::size_t index, ControllerButton button, bool pressed);
        Touch* findTouch(int64_t id);
        Touch* findAvailableTouch();

        std::array<Touch, maxTouches> touches {};
        std::array<Controller, maxControllers> controllers {};
    };

}

#endif
