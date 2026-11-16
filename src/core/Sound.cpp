#include "../../include/kit2d/core/Sound.hpp"
#include "../../include/kit2d/core/SDL2.hpp"

#include <cstring>
#include <limits>
#include <stdexcept>
#include <string>

namespace kit2d {

    Sound::Sound(const char* path) {
        loadFromFile(path);
    }

    void Sound::loadFromFile(const char* path) {
        if (!path)
            throw std::invalid_argument { "Sound path must not be null" };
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
        samples = std::move(result);
    }

    bool Sound::isLoaded() const {
        return static_cast<bool>(samples);
    }

}
