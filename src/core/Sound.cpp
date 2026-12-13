#include "kit2d/core/Sound.hpp"
#include "kit2d/platform/Backend.hpp"

#include <stdexcept>
#include <utility>

namespace kit2d {

    Sound::Sound(const char* path) {
        loadFromFile(path);
    }

    void Sound::loadFromFile(const char* path) {
        if (!path || !*path)
            throw std::invalid_argument { "Sound path must not be null" };
        auto loaded = platform::loadSoundSamples(path);
        if (!loaded || loaded->empty())
            throw std::runtime_error { std::string("Empty sound returned for ") + path };
        samples = std::move(loaded);
    }

    bool Sound::isLoaded() const {
        return static_cast<bool>(samples);
    }

}
