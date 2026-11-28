#include "kit2d/platform/Backend.hpp"
#include "SdlAudioFormat.hpp"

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
        const std::unique_ptr<Uint8, decltype(&SDL_free)> wav { buffer, SDL_free };
        if (length == 0 || length > static_cast<Uint32>(std::numeric_limits<int>::max()))
            throw std::invalid_argument { "Sound data must be nonempty and fit in memory" };

        Uint8* convertedBuffer = nullptr;
        int convertedLength = 0;
        if (!SDL_ConvertAudioSamples(&source, wav.get(), static_cast<int>(length), &audioFormat,
                &convertedBuffer, &convertedLength))
            throw std::runtime_error { SDL_GetError() };
        const std::unique_ptr<Uint8, decltype(&SDL_free)> converted { convertedBuffer, SDL_free };
        constexpr int frameBytes = sizeof(float) * audioFormat.channels;
        if (convertedLength <= 0 || convertedLength % frameBytes != 0)
            throw std::invalid_argument { "Sound must contain complete stereo frames" };

        auto result = std::make_shared<std::vector<float>>(convertedLength / sizeof(float));
        std::memcpy(result->data(), converted.get(), static_cast<std::size_t>(convertedLength));
        return result;
    }

}
