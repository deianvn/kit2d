#include "kit2d/platform/Backend.hpp"

#include <SDL.h>

#include <cstring>
#include <limits>
#include <stdexcept>

namespace kit2d::platform {

    std::shared_ptr<const std::vector<float>> loadSoundSamples(const char* path) {
        SDL_AudioSpec source {};
        Uint8* buffer = nullptr;
        Uint32 length = 0;
        if (!SDL_LoadWAV(path, &source, &buffer, &length))
            throw std::runtime_error { SDL_GetError() };
        const std::unique_ptr<Uint8, decltype(&SDL_FreeWAV)> wav { buffer, SDL_FreeWAV };
        SDL_AudioCVT conversion {};
        if (SDL_BuildAudioCVT(&conversion, source.format, source.channels, source.freq,
                AUDIO_F32SYS, 2, 48000) < 0)
            throw std::runtime_error { SDL_GetError() };
        if (length > static_cast<Uint32>(std::numeric_limits<int>::max()) ||
            length == 0)
            throw std::invalid_argument { "Sound data must be nonempty and fit in memory" };
        std::vector<Uint8> converted(static_cast<std::size_t>(length) * conversion.len_mult);
        std::memcpy(converted.data(), buffer, length);
        conversion.buf = converted.data();
        conversion.len = static_cast<int>(length);
        if (SDL_ConvertAudio(&conversion) < 0)
            throw std::runtime_error { SDL_GetError() };
        auto result = std::make_shared<std::vector<float>>(
            conversion.len_cvt / sizeof(float));
        if (result->empty() || result->size() % 2 != 0)
            throw std::invalid_argument { "Sound must contain complete stereo frames" };
        std::memcpy(result->data(), converted.data(), result->size() * sizeof(float));
        return result;
    }

}
