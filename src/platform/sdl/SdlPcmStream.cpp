#include "kit2d/core/PcmStream.hpp"
#include "kit2d/core/Err.hpp"

#include <SDL3/SDL_audio.h>
#include <limits>

namespace kit2d {
    namespace {
        constexpr int bytesPerFrame = 2 * sizeof(std::int16_t);
    }

    struct PcmStream::Impl {
        int rate {};
        std::unique_ptr<SDL_AudioStream, decltype(&SDL_DestroyAudioStream)> stream { nullptr,
            SDL_DestroyAudioStream };
    };

    PcmStream::PcmStream(int sampleRate) : impl(std::make_unique<Impl>()) {
        if (sampleRate <= 0)
            throw std::invalid_argument("Invalid PCM sample rate");
        impl->rate = sampleRate;
        const SDL_AudioSpec spec { SDL_AUDIO_S16, 2, sampleRate };
        impl->stream.reset(
            SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr)
        );
        if (!impl->stream)
            throw Err { SDL_GetError() };
        setPaused(false);
    }

    PcmStream::~PcmStream() = default;
    int PcmStream::sampleRate() const noexcept {
        return impl->rate;
    }

    std::size_t PcmStream::queuedFrames() const {
        const int bytes = SDL_GetAudioStreamQueued(impl->stream.get());
        if (bytes < 0)
            throw Err { SDL_GetError() };
        return static_cast<std::size_t>(bytes / bytesPerFrame);
    }

    void PcmStream::write(const std::int16_t* samples, std::size_t frames) {
        if (!samples || frames > std::numeric_limits<int>::max() / bytesPerFrame)
            throw std::invalid_argument("Invalid PCM buffer");
        if (!SDL_PutAudioStreamData(
                impl->stream.get(), samples, static_cast<int>(frames) * bytesPerFrame
            ))
            throw Err { SDL_GetError() };
    }

    void PcmStream::setPaused(bool paused) {
        auto* stream = impl->stream.get();
        if (!(paused ? SDL_PauseAudioStreamDevice(stream) : SDL_ResumeAudioStreamDevice(stream)))
            throw Err { SDL_GetError() };
    }

    void PcmStream::clear() {
        if (!SDL_ClearAudioStream(impl->stream.get()))
            throw Err { SDL_GetError() };
    }
}
