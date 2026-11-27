#include "kit2d/core/Sound.hpp"
#include "kit2d/platform/Backend.hpp"

#include <stdexcept>

namespace kit2d {

    Sound::Sound(const char* path) {
        loadFromFile(path);
    }

    void Sound::loadFromFile(const char* path) {
        if (!path)
            throw std::invalid_argument { "Sound path must not be null" };
        samples = platform::loadSoundSamples(path);
    }

    bool Sound::isLoaded() const {
        return static_cast<bool>(samples);
    }

}
