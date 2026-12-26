#pragma once

#include "SdlControllers.hpp"
#include <optional>

namespace kit2d::platform {
    class SdlEvents {
    public:
        SdlEvents(
            SDL_Window* window,
            SDL_Renderer* renderer,
            InputWriter& input
        )
            : window(window), renderer(renderer), controllers(input) {
        }
        bool poll(InputWriter& input);
        std::vector<ControllerInfo> devices() const {
            return controllers.devices();
        }

    private:
        void handle(const SDL_Event& event, InputWriter& input);
        void mouseButton(const SDL_MouseButtonEvent& event, InputWriter& input);
        void motion(const SDL_MouseMotionEvent& event, InputWriter& input);
        void finger(const SDL_TouchFingerEvent& event, InputWriter& input);
        void cancel(InputWriter& input);
        void toRender(float& x, float& y) const;

        SDL_Window* window;
        SDL_Renderer* renderer;
        SdlControllers controllers;
        std::optional<SDL_FingerID> primaryFinger;
        bool mouseHeld {};
        bool pointerLeftDown {};
        bool pointerRightDown {};
        float lastMouseX {};
        float lastMouseY {};
    };
}
