#include "SdlKeyboard.hpp"

#include <cctype>
#include <string_view>

namespace kit2d {
    namespace {
        struct Code {
            Key key;
            SDL_Scancode scan;
        };
        constexpr Code keys[] { { Key::Left, SDL_SCANCODE_LEFT },
            { Key::Right, SDL_SCANCODE_RIGHT }, { Key::Up, SDL_SCANCODE_UP },
            { Key::Down, SDL_SCANCODE_DOWN }, { Key::Space, SDL_SCANCODE_SPACE },
            { Key::Enter, SDL_SCANCODE_RETURN }, { Key::Escape, SDL_SCANCODE_ESCAPE },
            { Key::Tab, SDL_SCANCODE_TAB }, { Key::Backspace, SDL_SCANCODE_BACKSPACE },
            { Key::ShiftLeft, SDL_SCANCODE_LSHIFT }, { Key::ShiftRight, SDL_SCANCODE_RSHIFT },
            { Key::ControlLeft, SDL_SCANCODE_LCTRL }, { Key::ControlRight, SDL_SCANCODE_RCTRL },
            { Key::AltLeft, SDL_SCANCODE_LALT }, { Key::AltRight, SDL_SCANCODE_RALT },
            { Key::KeypadEnter, SDL_SCANCODE_KP_ENTER }, { Key::Select, SDL_SCANCODE_SELECT },
            { Key::Back, SDL_SCANCODE_AC_BACK }, { Key::Menu, SDL_SCANCODE_MENU },
            { Key::Equals, SDL_SCANCODE_EQUALS }, { Key::Plus, SDL_SCANCODE_KP_PLUS },
            { Key::Minus, SDL_SCANCODE_MINUS }, { Key::Num0, SDL_SCANCODE_0 } };

        Key physicalKey(SDL_Scancode scan) {
            if (scan >= SDL_SCANCODE_A && scan <= SDL_SCANCODE_Z)
                return static_cast<Key>(static_cast<int>(Key::A) + scan - SDL_SCANCODE_A);
            if (scan >= SDL_SCANCODE_1 && scan <= SDL_SCANCODE_9)
                return static_cast<Key>(static_cast<int>(Key::Num1) + scan - SDL_SCANCODE_1);
            if (scan >= SDL_SCANCODE_F1 && scan <= SDL_SCANCODE_F12)
                return static_cast<Key>(static_cast<int>(Key::F1) + scan - SDL_SCANCODE_F1);
            for (const auto& code : keys)
                if (code.scan == scan)
                    return code.key;
            return Key::Unknown;
        }

        Key logicalKey(SDL_Keycode code, Key fallback) {
            if (code >= SDLK_A && code <= SDLK_Z)
                return static_cast<Key>(static_cast<int>(Key::A) + code - SDLK_A);
            if (code >= SDLK_0 && code <= SDLK_9)
                return static_cast<Key>(static_cast<int>(Key::Num0) + code - SDLK_0);
            switch (code) {
            case SDLK_UP:
                return Key::Up;
            case SDLK_DOWN:
                return Key::Down;
            case SDLK_LEFT:
                return Key::Left;
            case SDLK_RIGHT:
                return Key::Right;
            case SDLK_SPACE:
                return Key::Space;
            case SDLK_RETURN:
                return Key::Enter;
            case SDLK_KP_ENTER:
                return Key::KeypadEnter;
            case SDLK_TAB:
                return Key::Tab;
            case SDLK_ESCAPE:
                return Key::Escape;
            case SDLK_BACKSPACE:
                return Key::Backspace;
            case SDLK_PLUS:
                return Key::Plus;
            case SDLK_MINUS:
                return Key::Minus;
            case SDLK_EQUALS:
                return Key::Equals;
            case SDLK_SELECT:
                return Key::Select;
            case SDLK_AC_BACK:
                return Key::Back;
            case SDLK_MENU:
                return Key::Menu;
            default:
                return fallback;
            }
        }

        char printable(SDL_Keycode key, SDL_Keymod mod) {
            if (mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_GUI))
                return 0;
            if (key < 32 || key > 126)
                return 0;
            if (!(mod & SDL_KMOD_SHIFT))
                return static_cast<char>(key);
            constexpr std::string_view unshifted = "1234567890-=[]\\;'`,./";
            constexpr std::string_view shifted = "!@#$%^&*()_+{}|:\"~<>?";
            const auto pos = unshifted.find(static_cast<char>(key));
            return pos == std::string_view::npos ? static_cast<char>(std::toupper(key))
                                                 : shifted[pos];
        }
    }

    std::uint16_t scanCode(Key key) noexcept {
        const auto index = static_cast<unsigned>(key);
        if (key >= Key::A && key <= Key::Z)
            return SDL_SCANCODE_A + index - static_cast<unsigned>(Key::A);
        if (key >= Key::Num1 && key <= Key::Num9)
            return SDL_SCANCODE_1 + index - static_cast<unsigned>(Key::Num1);
        if (key >= Key::F1 && key <= Key::F12)
            return SDL_SCANCODE_F1 + index - static_cast<unsigned>(Key::F1);
        for (const auto& code : keys)
            if (code.key == key)
                return code.scan;
        return SDL_SCANCODE_UNKNOWN;
    }

    void platform::handleKeyboard(const SDL_KeyboardEvent& event, InputWriter& input) {
        const bool pressed = event.type == SDL_EVENT_KEY_DOWN;
        const auto key = physicalKey(event.scancode);
        input.setKeyPressed(key, pressed, event.repeat);
        if (auto* frame = input.events()) {
            frame->controls.emplace_back(
                KeyEvent { logicalKey(event.key, key), static_cast<std::uint16_t>(event.scancode),
                    pressed, event.repeat, pressed ? printable(event.key, event.mod) : '\0' }
            );
        }
    }
}
