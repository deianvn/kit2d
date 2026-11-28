#ifndef KIT2D_PLATFORM_SDL_AUDIO_FORMAT_HPP
#define KIT2D_PLATFORM_SDL_AUDIO_FORMAT_HPP

#include <SDL3/SDL_audio.h>

namespace kit2d::platform {

    inline constexpr SDL_AudioSpec audioFormat { SDL_AUDIO_F32, 2, 48000 };

}

#endif
