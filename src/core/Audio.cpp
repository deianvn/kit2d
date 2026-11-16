#include "../../include/kit2d/core/Audio.hpp"
#include "../../include/kit2d/core/SDL2.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace {

    void validateVolume(float volume) {
        if (!std::isfinite(volume) || volume < 0.0f || volume > 1.0f)
            throw std::invalid_argument { "Audio volume must be between zero and one" };
    }

    class DeviceLock {
    public:
        explicit DeviceLock(SDL_AudioDeviceID device) : device(device) {
            SDL_LockAudioDevice(device);
        }
        ~DeviceLock() {
            SDL_UnlockAudioDevice(device);
        }

    private:
        SDL_AudioDeviceID device;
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

        SDL_AudioDeviceID device { 0 };
        Playback nextId { 1 };
        float volume { 1.0f };
        std::vector<Voice> voices;

        static void mix(void* userdata, Uint8* stream, int length) {
            auto& self = *static_cast<Impl*>(userdata);
            auto* output = reinterpret_cast<float*>(stream);
            const int count = length / sizeof(float);
            std::fill(output, output + count, 0.0f);
            for (auto& voice : self.voices) {
                if (voice.paused)
                    continue;
                for (int i = 0; i < count; ++i) {
                    if (voice.offset == voice.samples->size()) {
                        if (!voice.loop)
                            break;
                        voice.offset = 0;
                    }
                    output[i] += (*voice.samples)[voice.offset++] * voice.volume * self.volume;
                }
            }
            for (int i = 0; i < count; ++i)
                output[i] = std::clamp(output[i], -1.0f, 1.0f);
        }

        void prune() {
            voices.erase(std::remove_if(voices.begin(), voices.end(), [](const Voice& voice) {
                return !voice.loop && voice.offset == voice.samples->size();
            }), voices.end());
        }
    };

    Audio::Audio() : impl(std::make_unique<Impl>()) {
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
            throw std::runtime_error { SDL_GetError() };
        SDL_AudioSpec spec {};
        spec.freq = 48000;
        spec.format = AUDIO_F32SYS;
        spec.channels = 2;
        spec.samples = 1024;
        spec.callback = Impl::mix;
        spec.userdata = impl.get();
        impl->device = SDL_OpenAudioDevice(nullptr, 0, &spec, nullptr, 0);
        if (!impl->device) {
            const std::runtime_error error { SDL_GetError() };
            SDL_QuitSubSystem(SDL_INIT_AUDIO);
            throw error;
        }
        SDL_PauseAudioDevice(impl->device, 0);
    }

    Audio::~Audio() {
        SDL_CloseAudioDevice(impl->device);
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
        const DeviceLock lock { impl->device };
        impl->prune();
        const Playback id = impl->nextId++;
        impl->voices.push_back({ id, sound.samples, 0, volume, loop, false });
        return id;
    }

    void Audio::pause(Playback playback) {
        const DeviceLock lock { impl->device };
        for (auto& voice : impl->voices) {
            if (voice.id == playback)
                voice.paused = true;
        }
    }

    void Audio::resume(Playback playback) {
        const DeviceLock lock { impl->device };
        for (auto& voice : impl->voices) {
            if (voice.id == playback)
                voice.paused = false;
        }
    }

    void Audio::stop(Playback playback) {
        const DeviceLock lock { impl->device };
        impl->voices.erase(std::remove_if(impl->voices.begin(), impl->voices.end(),
            [playback](const Impl::Voice& voice) { return voice.id == playback; }),
            impl->voices.end());
    }

    bool Audio::isPlaying(Playback playback) const {
        const DeviceLock lock { impl->device };
        for (const auto& voice : impl->voices) {
            if (voice.id == playback)
                return !voice.paused && (voice.loop || voice.offset < voice.samples->size());
        }
        return false;
    }

    void Audio::stopAll() {
        const DeviceLock lock { impl->device };
        impl->voices.clear();
    }

    void Audio::setVolume(float volume) {
        validateVolume(volume);
        const DeviceLock lock { impl->device };
        impl->volume = volume;
    }

}
