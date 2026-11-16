#ifndef KIT2D_CORE_AUDIO_HPP
#define KIT2D_CORE_AUDIO_HPP

#include <cstdint>
#include <memory>

#include "Sound.hpp"

namespace kit2d {

    class Audio {
    public:
        using Playback = uint64_t;

        Audio();
        ~Audio();
        Audio(const Audio&) = delete;
        Audio& operator=(const Audio&) = delete;
        Playback play(
            const Sound& sound,
            float volume = 1.0f,
            bool loop = false
        );
        void pause(Playback playback);
        void resume(Playback playback);
        void stop(Playback playback);
        bool isPlaying(Playback playback) const;
        void stopAll();
        void setVolume(float volume);

    private:
        struct Impl;
        std::unique_ptr<Impl> impl;
    };

}

#endif
