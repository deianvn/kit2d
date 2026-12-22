#pragma once

#include "kit2d/platform/Backend.hpp"

#include <SDL3/SDL.h>
#include <map>

namespace kit2d::platform {
    class SdlControllers {
    public:
        explicit SdlControllers(InputWriter& input);
        std::vector<ControllerInfo> devices() const;
        void handle(const SDL_Event& event, InputWriter& input);
        int verticalNavigation() const;

    private:
        struct Device {
            ControllerInfo info;
            std::size_t slot { Input::maxControllers };
            std::unique_ptr<SDL_Gamepad, decltype(&SDL_CloseGamepad)> pad { nullptr,
                SDL_CloseGamepad };
            std::unique_ptr<SDL_Joystick, decltype(&SDL_CloseJoystick)> joystick { nullptr,
                SDL_CloseJoystick };
        };
        void open(SDL_JoystickID id, InputWriter& input);
        void close(SDL_JoystickID id, InputWriter& input);
        void button(const SDL_GamepadButtonEvent& event, InputWriter& input);
        void rawButton(const SDL_JoyButtonEvent& event, EventFrame& frame) const;
        bool isRaw(SDL_JoystickID id) const;
        std::map<SDL_JoystickID, Device> connected;
    };
}
