#include "kit2d/testing/Runtime.hpp"
#include <kit2d/core/Err.hpp>

#include <SDL3/SDL.h>

namespace kit2d::testing {
    namespace {
        void check(bool success) {
            if (!success)
                throw Err { SDL_GetError() };
        }

        SDL_Window* window() {
            int count = 0;
            const std::unique_ptr<SDL_Window*, decltype(&SDL_free)> windows {
                SDL_GetWindows(&count), SDL_free
            };
            if (!windows || count != 1)
                throw Err { "Expected one test window" };
            return windows.get()[0];
        }
    }

    void pushKey(
        Key key,
        bool pressed,
        bool repeat
    ) {
        SDL_Event event {};
        event.type = pressed ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
        event.key.scancode = static_cast<SDL_Scancode>(scanCode(key));
        event.key.key = SDL_GetKeyFromScancode(event.key.scancode, SDL_KMOD_NONE, false);
        event.key.down = pressed;
        event.key.repeat = repeat;
        check(SDL_PushEvent(&event));
    }

    void click(
        MouseButton button,
        float x,
        float y
    ) {
        SDL_Event event {};
        event.button.button = button == MouseButton::Primary ? SDL_BUTTON_LEFT
            : button == MouseButton::Secondary               ? SDL_BUTTON_RIGHT
                                                             : SDL_BUTTON_MIDDLE;
        event.button.x = x;
        event.button.y = y;
        event.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
        event.button.down = true;
        check(SDL_PushEvent(&event));
        event.type = SDL_EVENT_MOUSE_BUTTON_UP;
        event.button.down = false;
        check(SDL_PushEvent(&event));
    }

    void loseFocus() {
        SDL_Event event {};
        event.type = SDL_EVENT_WINDOW_FOCUS_LOST;
        event.window.windowID = SDL_GetWindowID(window());
        check(SDL_PushEvent(&event));
    }

    void resizeWindow(int width, int height) {
        check(SDL_SetWindowSize(window(), width, height));
    }

    void saveFrame(const char* path) {
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels {
            SDL_RenderReadPixels(SDL_GetRenderer(window()), nullptr), SDL_DestroySurface
        };
        check(pixels && SDL_SaveBMP(pixels.get(), path));
    }

    struct VirtualController::Impl {
        SDL_JoystickID id {};
        SDL_Joystick* joystick {};
        ~Impl() {
            if (joystick)
                SDL_CloseJoystick(joystick);
            if (id && !SDL_DetachVirtualJoystick(id))
                SDL_LogError(SDL_LOG_CATEGORY_INPUT, "%s", SDL_GetError());
        }
    };

    VirtualController::VirtualController(
        const char* name,
        int buttons,
        int axes,
        int hats,
        const std::string& mapping
    )
        : impl(std::make_unique<Impl>()) {
        SDL_VirtualJoystickDesc desc;
        SDL_INIT_INTERFACE(&desc);
        desc.type = SDL_JOYSTICK_TYPE_UNKNOWN;
        desc.name = name;
        desc.nbuttons = buttons;
        desc.naxes = axes;
        desc.nhats = hats;
        impl->id = SDL_AttachVirtualJoystick(&desc);
        check(impl->id != 0);
        if (!mapping.empty()) {
            char guid[33];
            SDL_GUIDToString(SDL_GetJoystickGUIDForID(id()), guid, sizeof(guid));
            const auto text = std::string(guid) + "," + name + "," + mapping;
            check(SDL_AddGamepadMapping(text.c_str()) >= 0);
        }
        impl->joystick = SDL_OpenJoystick(id());
        check(impl->joystick != nullptr);
    }

    VirtualController::~VirtualController() = default;
    DeviceId VirtualController::id() const {
        return impl->id;
    }
    void VirtualController::disconnect() {
        impl.reset();
    }

    void VirtualController::button(int index, bool pressed) {
        check(SDL_SetJoystickVirtualButton(impl->joystick, index, pressed));
        SDL_UpdateJoysticks();
    }

    void VirtualController::axis(int index, std::int16_t value) {
        check(SDL_SetJoystickVirtualAxis(impl->joystick, index, value));
        SDL_UpdateJoysticks();
    }

    void VirtualController::touchpadContact() {
        SDL_Event event {};
        event.type = SDL_EVENT_GAMEPAD_TOUCHPAD_DOWN;
        event.gtouchpad.which = id();
        event.gtouchpad.pressure = 1.0f;
        check(SDL_PushEvent(&event));
    }
}
