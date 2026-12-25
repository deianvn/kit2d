#include "kit2d/core/Flags.hpp"

#include <limits>

namespace kit2d {

    const uint32_t Flags::INIT_TIMER = 1u << 0;
    const uint32_t Flags::INIT_AUDIO = 1u << 1;
    const uint32_t Flags::INIT_VIDEO = 1u << 2;
    const uint32_t Flags::INIT_JOYSTICK = 1u << 3;
    const uint32_t Flags::INIT_HAPTIC = 1u << 4;
    const uint32_t Flags::INIT_GAMECONTROLLER = 1u << 5;
    const uint32_t Flags::INIT_EVENTS = 1u << 6;
    const uint32_t Flags::INIT_NOPARACHUTE = 1u << 7;
    const uint32_t Flags::INIT_BACKGROUND_GAMEPADS = 1u << 8;
    const uint32_t Flags::INIT_EVERYTHING = INIT_TIMER | INIT_AUDIO | INIT_VIDEO | INIT_JOYSTICK |
        INIT_HAPTIC | INIT_GAMECONTROLLER | INIT_EVENTS;

    const uint32_t Flags::WINDOW_FULLSCREEN = 1u << 0;
    const uint32_t Flags::WINDOW_FULLSCREEN_DESKTOP = 1u << 1;
    const uint32_t Flags::WINDOW_OPENGL = 1u << 2;
    const uint32_t Flags::WINDOW_SHOWN = 1u << 3;
    const uint32_t Flags::WINDOW_HIDDEN = 1u << 4;
    const uint32_t Flags::WINDOW_BORDERLESS = 1u << 5;
    const uint32_t Flags::WINDOW_RESIZABLE = 1u << 6;
    const uint32_t Flags::WINDOW_MINIMIZED = 1u << 7;
    const uint32_t Flags::WINDOW_MAXIMIZED = 1u << 8;
    const uint32_t Flags::WINDOW_INPUT_GRABBED = 1u << 9;
    const uint32_t Flags::WINDOW_INPUT_FOCUS = 1u << 10;
    const uint32_t Flags::WINDOW_MOUSE_FOCUS = 1u << 11;
    const uint32_t Flags::WINDOW_FOREIGN = 1u << 12;
    const uint32_t Flags::WINDOW_ALLOW_HIGHDPI = 1u << 13;
    const uint32_t Flags::WINDOW_MOUSE_CAPTURE = 1u << 14;
    const uint32_t Flags::WINDOW_ALWAYS_ON_TOP = 1u << 15;
    const uint32_t Flags::WINDOW_SKIP_TASKBAR = 1u << 16;
    const uint32_t Flags::WINDOW_UTILITY = 1u << 17;
    const uint32_t Flags::WINDOW_TOOLTIP = 1u << 18;
    const uint32_t Flags::WINDOW_POPUP_MENU = 1u << 19;
    const uint32_t Flags::WINDOW_UI = 1u << 20;
    const uint32_t Flags::WINDOW_TRANSPARENT = 1u << 21;

    const int Flags::WINDOWPOS_CENTERED = std::numeric_limits<int>::min();
    const int Flags::WINDOWPOS_UNDEFINED = std::numeric_limits<int>::min() + 1;

}
