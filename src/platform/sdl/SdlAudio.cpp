#include "kit2d/core/Audio.hpp"
#include "SdlAudioFormat.hpp"

#include <SDL3/SDL_init.h>
#include <SDL3/SDL_mutex.h>
#include <SDL3/SDL_thread.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <list>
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
        std::list<Voice> voices;
        std::list<Voice> finished;
        SDL_Semaphore* finishedSignal { nullptr };
        SDL_Thread* cleanupThread { nullptr };
        std::atomic<bool> closing { false };

        ~Impl() {
            if (cleanupThread) {
                closing.store(true);
                SDL_SignalSemaphore(finishedSignal);
                SDL_WaitThread(cleanupThread, nullptr);
            }
            if (stream)
                SDL_DestroyAudioStream(stream);
            if (finishedSignal)
                SDL_DestroySemaphore(finishedSignal);
        }

        static int SDLCALL releaseFinished(void* userdata) {
            auto& self = *static_cast<Impl*>(userdata);
            for (;;) {
                SDL_WaitSemaphore(self.finishedSignal);
                if (self.closing.load())
                    return 0;
                // Take ownership under the stream lock and free PCM after unlocking.
                std::list<Voice> released;
                if (!SDL_LockAudioStream(self.stream))
                    return 1;
                released.splice(released.end(), self.finished);
                SDL_UnlockAudioStream(self.stream);
            }
        }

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
            if (voices.empty())
                return;
            const bool hadFinished = !finished.empty();
            for (auto next = voices.begin(); next != voices.end();) {
                const auto current = next++;
                auto& voice = *current;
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
                if (!voice.loop && voice.offset == voice.samples->size())
                    finished.splice(finished.end(), voices, current);
            }
            if (!hadFinished && !finished.empty())
                SDL_SignalSemaphore(finishedSignal);
            for (std::size_t i = 0; i < count; ++i)
                output[i] = std::clamp(output[i], -1.0f, 1.0f);
        }
    };

    Audio::Audio() : impl(std::make_unique<Impl>()) {
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
            throw std::runtime_error { SDL_GetError() };
        impl->stream = SDL_OpenAudioDeviceStream(
            SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &platform::audioFormat, Impl::feed, impl.get()
        );
        if (impl->stream)
            impl->finishedSignal = SDL_CreateSemaphore(0);
        if (impl->finishedSignal)
            impl->cleanupThread = SDL_CreateThread(Impl::releaseFinished, "Kit2D audio cleanup", impl.get());
        if (!impl->cleanupThread || !SDL_ResumeAudioStreamDevice(impl->stream)) {
            const std::runtime_error error { SDL_GetError() };
            impl.reset();
            SDL_QuitSubSystem(SDL_INIT_AUDIO);
            throw error;
        }
    }

    Audio::~Audio() {
        impl.reset();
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
        impl->voices.remove_if([playback](const Impl::Voice& voice) { return voice.id == playback; });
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
