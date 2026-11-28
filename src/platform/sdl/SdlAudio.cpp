#include "kit2d/core/Audio.hpp"
#include "SdlAudioFormat.hpp"

#include <SDL3/SDL_init.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace {

    void validateVolume(float volume) {
        if (!std::isfinite(volume) || volume < 0.0f || volume > 1.0f)
            throw std::invalid_argument { "Audio volume must be between zero and one" };
    }

    class StreamLock {
    public:
        explicit StreamLock(SDL_AudioStream* stream) : stream(stream) {
            if (!SDL_LockAudioStream(stream))
                throw std::runtime_error { SDL_GetError() };
        }
        ~StreamLock() {
            SDL_UnlockAudioStream(stream);
        }

    private:
        SDL_AudioStream* stream;
    };

}

namespace kit2d {

    struct Audio::Impl {
        struct Voice {
            Playback id;
            std::shared_ptr<const std::vector<float>> samples;
            std::size_t offset { 0 };
            float volume;
            bool loop;
            bool paused { false };
        };

        SDL_AudioStream* stream { nullptr };
        Playback nextId { 1 };
        float volume { 1.0f };
        std::vector<Voice> voices;

        static void SDLCALL feed(void* userdata, SDL_AudioStream* stream, int additionalBytes, int) {
            if (additionalBytes <= 0)
                return;

            auto& self = *static_cast<Impl*>(userdata);
            constexpr std::size_t channels = platform::audioFormat.channels;
            constexpr std::size_t frameBytes = channels * sizeof(float);
            constexpr std::size_t blockFrames = 1024;
            std::array<float, blockFrames * channels> samples;
            auto framesRemaining = (static_cast<std::size_t>(additionalBytes) + frameBytes - 1) /
                frameBytes;

            while (framesRemaining > 0) {
                const auto frames = std::min(framesRemaining, blockFrames);
                self.mix(samples.data(), frames * channels);
                if (!SDL_PutAudioStreamData(stream, samples.data(), static_cast<int>(frames * frameBytes)))
                    return;
                framesRemaining -= frames;
            }
        }

        void mix(float* output, std::size_t count) {
            std::fill_n(output, count, 0.0f);
            for (auto& voice : voices) {
                if (voice.paused)
                    continue;
                const float gain = voice.volume * volume;
                for (std::size_t i = 0; i < count; ++i) {
                    if (voice.offset == voice.samples->size()) {
                        if (!voice.loop)
                            break;
                        voice.offset = 0;
                    }
                    output[i] += (*voice.samples)[voice.offset++] * gain;
                }
            }
            for (std::size_t i = 0; i < count; ++i)
                output[i] = std::clamp(output[i], -1.0f, 1.0f);
        }

        void prune() {
            voices.erase(std::remove_if(voices.begin(), voices.end(), [](const Voice& voice) {
                return !voice.loop && voice.offset == voice.samples->size();
            }), voices.end());
        }
    };

    Audio::Audio() : impl(std::make_unique<Impl>()) {
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
            throw std::runtime_error { SDL_GetError() };
        impl->stream = SDL_OpenAudioDeviceStream(
            SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &platform::audioFormat, Impl::feed, impl.get()
        );
        if (!impl->stream || !SDL_ResumeAudioStreamDevice(impl->stream)) {
            const std::runtime_error error { SDL_GetError() };
            if (impl->stream)
                SDL_DestroyAudioStream(impl->stream);
            SDL_QuitSubSystem(SDL_INIT_AUDIO);
            throw error;
        }
    }

    Audio::~Audio() {
        SDL_DestroyAudioStream(impl->stream);
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }

    Audio::Playback Audio::play(
        const Sound& sound,
        float volume,
        bool loop
    ) {
        validateVolume(volume);
        if (!sound.samples)
            throw std::logic_error { "Load a sound before playing it" };
        const StreamLock lock { impl->stream };
        impl->prune();
        const Playback id = impl->nextId++;
        impl->voices.push_back({ id, sound.samples, 0, volume, loop, false });
        return id;
    }

    void Audio::pause(Playback playback) {
        const StreamLock lock { impl->stream };
        for (auto& voice : impl->voices) {
            if (voice.id == playback)
                voice.paused = true;
        }
    }

    void Audio::resume(Playback playback) {
        const StreamLock lock { impl->stream };
        for (auto& voice : impl->voices) {
            if (voice.id == playback)
                voice.paused = false;
        }
    }

    void Audio::stop(Playback playback) {
        const StreamLock lock { impl->stream };
        impl->voices.erase(std::remove_if(impl->voices.begin(), impl->voices.end(),
            [playback](const Impl::Voice& voice) { return voice.id == playback; }),
            impl->voices.end());
    }

    bool Audio::isPlaying(Playback playback) const {
        const StreamLock lock { impl->stream };
        for (const auto& voice : impl->voices) {
            if (voice.id == playback)
                return !voice.paused && (voice.loop || voice.offset < voice.samples->size());
        }
        return false;
    }

    void Audio::stopAll() {
        const StreamLock lock { impl->stream };
        impl->voices.clear();
    }

    void Audio::setVolume(float volume) {
        validateVolume(volume);
        const StreamLock lock { impl->stream };
        impl->volume = volume;
    }

}
