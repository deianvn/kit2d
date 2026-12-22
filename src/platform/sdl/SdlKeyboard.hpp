#pragma once

#include "kit2d/platform/Backend.hpp"
#include <SDL3/SDL.h>

namespace kit2d::platform {
    void handleKeyboard(const SDL_KeyboardEvent& event, InputWriter& input);
}
