#pragma once

#include "Input.hpp"

#include <string>
#include <variant>
#include <vector>

namespace kit2d {

    enum class MouseMode { Pointer, EmulateTouch };
    enum class TouchPhase { Down, Move, Up, Cancel };

    // Positions are in render coordinates, including logical presentation and HiDPI.
    struct PointerEvent {
        float x {}, y {};
        bool leftClick {}, rightClick {};
        int scrollY {};
        float scrollDeltaY {};
    };

    struct TouchEvent {
        TouchPhase phase {};
        float x {}, y {};
        bool fromMouse {};
    };

    using PointerInput = std::variant<PointerEvent, TouchEvent>;

    // Logical key for commands, physical scan code for user-configurable bindings.
    struct KeyEvent {
        Key key {};
        std::uint16_t scanCode {};
        bool pressed {}, repeat {};
        char text {}; // Printable ASCII, zero for commands and modified shortcuts.
    };

    std::uint16_t scanCode(Key key) noexcept;

    // Per-frame text field input. Non-text keys can still navigate the form.
    struct TextInput {
        std::vector<char> typedChars;
        bool backspacePressed {};
        Key commandKey(const KeyEvent& event, bool editing);
    };

    using DeviceId = std::uint32_t;
    enum class ControllerType { Generic, PlayStation3, PlayStation4, PlayStation5, Xbox, Switch };
    enum class ControllerAxis { LeftX, LeftY, RightX, RightY, LeftTrigger, RightTrigger };

    struct ControllerInfo {
        DeviceId id {};
        std::string name, serial, path;
        std::uint16_t vendor {}, product {};
        ControllerType type {};
        bool mapped {};
    };

    struct DeviceRemoved {
        DeviceId id;
    };
    struct ButtonEvent {
        DeviceId id;
        ControllerButton button;
        bool pressed;
    };
    struct AxisEvent {
        DeviceId id;
        ControllerAxis axis;
        float value;
    };
    struct RawButtonEvent {
        DeviceId id;
        std::uint8_t button;
        bool pressed;
        bool mappedDevice;
    };
    struct RawAxisEvent {
        DeviceId id;
        std::uint8_t axis;
        float value;
    };
    struct HatEvent {
        DeviceId id;
        bool up, down, left, right;
    };
    enum class WindowEvent { FocusLost, KeyboardChanged };

    using ControlEvent = std::variant<
        KeyEvent, ControllerInfo, DeviceRemoved, ButtonEvent, AxisEvent, RawButtonEvent,
        RawAxisEvent, HatEvent, WindowEvent>;

    // For hosts with their own frame loop. Each stream preserves arrival order,
    // including both edges of a press that starts and ends within one frame.
    struct EventFrame {
        bool quitRequested {};
        bool enteredBackground {}, enteredForeground {}, renderReset {};
        bool focused {};
        int verticalNavigation {}; // Live keyboard/D-pad/left stick: -1 up, +1 down.
        std::vector<ControlEvent> controls;
        std::vector<PointerInput> pointerEvents;
    };

}
